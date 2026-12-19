#!/usr/bin/env python3
"""Tkinter panel for the read-only NiceMCU Android diagnostics workflow."""
from __future__ import annotations

import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk
from tkinter.scrolledtext import ScrolledText

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts" / "install_and_verify.sh"
DEFAULT_PACKAGE = ROOT / "dist" / "nicemcu-diag_1.0.0_all.deb"


class DiagnosticsPanel(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("NiceMCU 32S · Android Diagnostics")
        self.geometry("780x520")
        self.minsize(640, 420)
        self.events: queue.Queue[tuple[str, str]] = queue.Queue()
        self.running = False
        self.package = tk.StringVar(value=str(DEFAULT_PACKAGE))
        self.serial = tk.StringVar()
        self._build_ui()
        self.after(100, self._drain_events)

    def _build_ui(self) -> None:
        main = ttk.Frame(self, padding=12)
        main.pack(fill="both", expand=True)
        ttk.Label(main, text="NiceMCU 32S · diagnóstico no intrusivo", font=("TkDefaultFont", 14, "bold")).pack(anchor="w")
        ttk.Label(main, text="No desbloquea, flashea, reinicia ni ejecuta comandos arbitrarios en Android.").pack(anchor="w", pady=(2, 12))

        form = ttk.LabelFrame(main, text="Configuración", padding=8)
        form.pack(fill="x")
        ttk.Label(form, text="Paquete .deb:").grid(row=0, column=0, sticky="w")
        ttk.Entry(form, textvariable=self.package).grid(row=0, column=1, sticky="ew", padx=6)
        ttk.Button(form, text="Buscar…", command=self._choose_package).grid(row=0, column=2)
        ttk.Label(form, text="Serial ADB (opcional):").grid(row=1, column=0, sticky="w", pady=(8, 0))
        ttk.Entry(form, textvariable=self.serial).grid(row=1, column=1, sticky="ew", padx=6, pady=(8, 0))
        form.columnconfigure(1, weight=1)

        buttons = ttk.Frame(main)
        buttons.pack(fill="x", pady=10)
        actions = [
            ("Instalar y verificar", self._install_verify),
            ("ADB devices", lambda: self._run(["adb", "devices", "-l"])),
            ("Estado ADB", self._adb_state),
            ("Propiedades", self._adb_properties),
            ("Logcat (40 líneas)", self._adb_log),
            ("Limpiar", self._clear_output),
        ]
        for label, action in actions:
            ttk.Button(buttons, text=label, command=action).pack(side="left", padx=(0, 6))

        self.status = ttk.Label(main, text="Listo")
        self.status.pack(anchor="w")
        self.output = ScrolledText(main, wrap="none", height=18, state="disabled")
        self.output.pack(fill="both", expand=True, pady=(6, 0))

    def _choose_package(self) -> None:
        selected = filedialog.askopenfilename(filetypes=[("Debian package", "*.deb"), ("All files", "*")])
        if selected:
            self.package.set(selected)

    def _append(self, text: str) -> None:
        self.output.configure(state="normal")
        self.output.insert("end", text)
        self.output.see("end")
        self.output.configure(state="disabled")

    def _clear_output(self) -> None:
        self.output.configure(state="normal")
        self.output.delete("1.0", "end")
        self.output.configure(state="disabled")

    def _command_with_serial(self, command: list[str]) -> list[str]:
        serial = self.serial.get().strip()
        if serial:
            if any(ch not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._:-" for ch in serial):
                raise ValueError("El serial ADB contiene caracteres no permitidos.")
            return [command[0], "-s", serial, *command[1:]]
        return command

    def _adb_state(self) -> None:
        self._run(self._command_with_serial(["adb", "get-state"]))

    def _adb_properties(self) -> None:
        def worker() -> None:
            for prop in ("ro.product.model", "ro.build.version.release", "ro.boot.verifiedbootstate", "ro.boot.flash.locked"):
                self._run_sync(self._command_with_serial(["adb", "shell", "getprop", prop]))
        self._start_worker(worker)

    def _adb_log(self) -> None:
        self._run(self._command_with_serial(["adb", "logcat", "-d", "-t", "40"]))

    def _install_verify(self) -> None:
        package = Path(self.package.get()).expanduser()
        if not package.is_file() or package.suffix != ".deb":
            messagebox.showerror("Paquete no válido", "Selecciona un archivo .deb existente.")
            return
        command = [str(SCRIPT), "--package", str(package)]
        serial = self.serial.get().strip()
        if serial:
            command += ["--serial", serial]
        self._run(command)

    def _run(self, command: list[str]) -> None:
        self._start_worker(lambda: self._run_sync(command))

    def _run_sync(self, command: list[str]) -> None:
        self.events.put(("status", "Ejecutando: " + " ".join(command)))
        try:
            process = subprocess.Popen(command, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
        except OSError as exc:
            self.events.put(("output", f"Error al iniciar el proceso: {exc}\n"))
            self.events.put(("done", "Error"))
            return
        assert process.stdout is not None
        for line in process.stdout:
            self.events.put(("output", line))
        result = process.wait()
        self.events.put(("done", f"Finalizado con código {result}"))

    def _start_worker(self, target) -> None:
        if self.running:
            messagebox.showinfo("Proceso en curso", "Espera a que termine la operación actual.")
            return
        self.running = True
        threading.Thread(target=target, daemon=True).start()

    def _drain_events(self) -> None:
        try:
            while True:
                kind, value = self.events.get_nowait()
                if kind == "output":
                    self._append(value)
                elif kind == "status":
                    self.status.configure(text=value)
                elif kind == "done":
                    self.running = False
                    self.status.configure(text=value)
        except queue.Empty:
            pass
        self.after(100, self._drain_events)


if __name__ == "__main__":
    if sys.version_info < (3, 9):
        raise SystemExit("Se requiere Python 3.9 o posterior.")
    DiagnosticsPanel().mainloop()
