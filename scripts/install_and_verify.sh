#!/bin/sh
set -eu

usage() {
  cat <<'USAGE'
Uso: scripts/install_and_verify.sh [--package RUTA] [--serial SERIAL]

Instala nicemcu-diag desde un .deb local y ejecuta comprobaciones no intrusivas:
- versión del paquete
- dispositivos ADB autorizados
- estado ADB
- propiedades Android fijas de solo lectura
- resumen limitado de logcat

No desbloquea, reinicia, flashea, instala APKs ni ejecuta comandos arbitrarios.
USAGE
}

package=""
serial=""
while [ "$#" -gt 0 ]; do
  case "$1" in
    --package)
      [ "$#" -ge 2 ] || { usage >&2; exit 2; }
      package=$2; shift 2;;
    --serial)
      [ "$#" -ge 2 ] || { usage >&2; exit 2; }
      serial=$2; shift 2;;
    -h|--help) usage; exit 0;;
    *) printf 'Argumento desconocido: %s\n' "$1" >&2; usage >&2; exit 2;;
  esac
done

root_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ -z "$package" ]; then
  package=$root_dir/dist/nicemcu-diag_1.0.0_all.deb
fi
[ -f "$package" ] || { printf 'No existe el paquete: %s\n' "$package" >&2; exit 2; }
command -v adb >/dev/null 2>&1 || { printf 'Falta adb. Instálalo con: sudo apt install adb\n' >&2; exit 3; }
command -v dpkg >/dev/null 2>&1 || { printf 'Falta dpkg. Este script requiere Debian/Ubuntu.\n' >&2; exit 3; }

printf '%s\n' '== Instalando nicemcu-diag =='
if [ "$(id -u)" -eq 0 ]; then
  dpkg -i "$package"
else
  command -v sudo >/dev/null 2>&1 || { printf 'Se requiere sudo para instalar el paquete.\n' >&2; exit 3; }
  sudo dpkg -i "$package"
fi

adb_args=""
if [ -n "$serial" ]; then
  case "$serial" in *[!A-Za-z0-9._:-]*) printf 'Serial inválido.\n' >&2; exit 2;; esac
  adb_args="-s $serial"
fi

printf '%s\n' '== ADB devices =='
# shellcheck disable=SC2086
adb $adb_args devices -l
printf '%s\n' '== ADB state =='
# shellcheck disable=SC2086
adb $adb_args get-state
printf '%s\n' '== Read-only Android properties =='
# These are fixed getprop reads, not arbitrary shell input.
# shellcheck disable=SC2086
adb $adb_args shell getprop ro.product.model
# shellcheck disable=SC2086
adb $adb_args shell getprop ro.build.version.release
# shellcheck disable=SC2086
adb $adb_args shell getprop ro.boot.verifiedbootstate
# shellcheck disable=SC2086
adb $adb_args shell getprop ro.boot.flash.locked
printf '%s\n' '== Last 40 log lines =='
# shellcheck disable=SC2086
adb $adb_args logcat -d -t 40
printf '%s\n' 'Verificación completada; no se realizaron cambios en Android.'
