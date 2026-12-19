# NiceMCU 32S Android Diagnostics

Firmware BLE y herramienta Linux para comunicación y diagnóstico no intrusivo con Android. El firmware está pensado para placas NiceMCU 32S basadas en ESP32 y expone un servicio BLE de solo lectura. La herramienta `nicemcu-diag` consulta ADB, `logcat` y variables de fastboot sin desbloquear el bootloader, flashear imágenes, reiniciar el teléfono, instalar APKs ni ejecutar comandos arbitrarios.

## Firmware

Abre `firmware/nicemcu_android_diag.ino` en Arduino IDE o PlatformIO, selecciona una placa ESP32 compatible y carga el sketch. La aplicación Android puede descubrir `NiceMCU-32S-Diag`, escribir `PING`, `INFO` o `STATUS` en la característica CMD y leer/notificar la respuesta en RESP. Cambia los UUID solo si tu aplicación ya usa otros.

## Paquete Debian

En Debian 12/Ubuntu 24.04:

```sh
make test
make package-deb
sudo apt install ./dist/nicemcu-diag_1.0.0_all.deb
```

Dependencias de ejecución: `adb`, `fastboot` y `coreutils`. Usa un cable USB y habilitación de depuración USB autorizada en tu propio dispositivo. Ejemplos:

```sh
nicemcu-diag adb-state
nicemcu-diag adb-properties
nicemcu-diag adb-log --lines 200
nicemcu-diag fastboot-state
nicemcu-diag report > diagnostico.txt
```

`fastboot getvar` puede escribir sus respuestas en stderr; el programa las conserva deliberadamente. La ausencia de un dispositivo conectado se muestra como error operativo, no como una acción de modificación.

## Seguridad y alcance

No se incluyen técnicas de bypass, explotación, rooting, desbloqueo, flashing ni ejecución remota ni comandos arbitrarios. Antes de usar ADB, verifica que el dispositivo y la autorización USB te pertenecen o que tienes permiso explícito. El firmware no recibe comandos Android: solo expone estado propio de la placa.

## Desarrollo

`make install DESTDIR=/tmp/stage PREFIX=/usr` instala de forma aislada; `make clean` elimina artefactos. El proyecto evita red durante build y tests y usa una licencia MIT. El paquete está dirigido a Debian/Ubuntu por disponibilidad de `dpkg-deb`; la lógica es POSIX y puede adaptarse a RPM posteriormente.

## DEV2.0: pantalla TFT y táctil

La revisión objetivo es **NiceMCU-32S DEV2.0 / Sparkleiot XH32S**. Su TFT es un **ST7789 de 240×320** y el táctil es un **CST816D**. El pinout es:

| Función | GPIO/configuración |
|---|---|
| TFT MOSI | GPIO13 |
| TFT SCLK | GPIO14 |
| TFT CS | GPIO15 |
| TFT DC | GPIO12 |
| TFT SPI | 24 MHz, sin MISO |
| Touch SDA/SCL | GPIO33 / GPIO32 |
| Touch INT | GPIO36, solo entrada |
| Touch I²C | dirección `0x15`, 400 kHz |
| Retroiluminación | GPIO25, PWM 400 Hz, activo alto |
| BOOT | GPIO0, activo bajo, `INPUT_PULLUP` |
| ADC de placa | GPIO34, solo entrada |
| Pulso de arranque | GPIO2, 20 ms bajo y luego alto |
| Reset común | `EN` del módulo; no tratar como GPIO normal |

La pantalla usa orientación vertical, con origen táctil en la esquina superior izquierda: X=0..239 e Y=0..319. No reutilices GPIO0, 12–15, 25, 32–34, 36 ni GPIO2 para otras funciones.

### Compilar y cargar el firmware

Con PlatformIO:

```sh
pio run -e nicemcu-32s-dev20
pio device monitor -b 115200
pio run -e nicemcu-32s-dev20 -t upload
```

Con Arduino IDE 2.x instala `esp32 by Espressif Systems 3.x`, selecciona `ESP32 Dev Module` y usa: Flash 4 MB, DIO/40 MHz, `Default 4MB with spiffs`, PSRAM desactivada y borrado completo desactivado. Suelta BOOT durante el arranque normal.

La configuración reproducible está en [`platformio.ini`](platformio.ini) y [`firmware/BoardConfig.h`](firmware/BoardConfig.h). El firmware BLE de esta primera entrega usa la radio BLE y no dibuja todavía la interfaz TFT; estos pines quedan documentados para la siguiente integración de pantalla/táctil.

## Fuentes de hardware

- [Repositorio oficial NiceMCU-32S-DEV_2.8IPS](https://github.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS)
- [Pinout oficial BoardConfig.h](https://raw.githubusercontent.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS/main/Factory_UI/BoardConfig.h)
- [Guía oficial de instalación y diagnóstico](https://raw.githubusercontent.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS/main/Factory_UI/README.md)
