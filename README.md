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

## Interfaz gráfica TFT

`firmware/nicemcu_tft_ui.ino` es una interfaz mínima de diagnóstico para la DEV2.0. Inicializa la ST7789 por SPI con MOSI=13, SCLK=14, CS=15 y DC=12 a 24 MHz; inicializa el CST816D por I²C con SDA=33, SCL=32, INT=36 y dirección `0x15`; enciende la retroiluminación por PWM en GPIO25 a 400 Hz. Muestra el estado de la pantalla, el estado del bus táctil y las coordenadas X/Y en tiempo real. No envía comandos a Android.

El ejemplo usa [Arduino_GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) y Arduino-ESP32 3.x. La dependencia está declarada en `platformio.ini`:

```sh
pio run -e nicemcu-32s-dev20 --target clean
pio run -e nicemcu-32s-dev20
pio run -e nicemcu-32s-dev20 -t upload
pio device monitor -b 115200
```

El controlador CST816D se consulta cada 50 ms. El registro de contacto empieza en `0x02`; el ejemplo interpreta el número de dedos, X e Y y limita los valores a 240×320. Si tu revisión de pantalla tiene otra orientación, cambia `gfx->setRotation(0)` y valida los ejes antes de usar gestos.

### Calibración automática

En el primer arranque, o cuando se mantiene pulsado **BOOT** durante el arranque del firmware, aparece un asistente de cuatro puntos en las esquinas de la pantalla. Toca cada objetivo y suéltalo. El firmware toma varias muestras del CST816D, calcula los límites X/Y, los guarda en NVS bajo `touchcal` y remapea las coordenadas a 0..239 y 0..319. Los arranques siguientes reutilizan esos valores sin repetir el asistente.

Si el asistente no recibe una pulsación en 15 segundos, conserva los límites por defecto y muestra `CAL: DEFAULT/ERROR`. Repite el proceso manteniendo BOOT pulsado mientras reinicias la placa. El monitor serie a 115200 muestra los límites calculados, por ejemplo `CALIBRATION xmin=... xmax=... ymin=... ymax=...`.

## Instalación automática y verificación ADB

Desde la raíz del repositorio, el siguiente script instala el paquete local y ejecuta consultas de solo lectura:

```sh
chmod +x scripts/install_and_verify.sh
scripts/install_and_verify.sh
```

Opcionalmente puede seleccionarse un paquete o un dispositivo concreto:

```sh
scripts/install_and_verify.sh --package ./dist/nicemcu-diag_1.0.0_all.deb
scripts/install_and_verify.sh --serial ABC123456
```

El script requiere Debian/Ubuntu, `sudo` para la instalación si no se ejecuta como root, y `adb` en el `PATH`. Pide autorización USB en el teléfono si aparece el diálogo correspondiente. Verifica `adb devices`, `adb get-state`, cuatro propiedades fijas mediante `getprop` y las últimas 40 líneas de `logcat`; no desbloquea, reinicia, flashea, instala APKs ni acepta comandos arbitrarios.

## Panel Tkinter

Para ejecutar el flujo mediante una interfaz gráfica instala Python 3 y Tkinter (`sudo apt install python3 python3-tk adb` en Debian/Ubuntu) y ejecuta:

```sh
python3 tools/nicemcu_diag_panel.py
# o
make panel
```

El panel permite elegir el `.deb`, introducir opcionalmente el serial ADB y ejecutar `Instalar y verificar`, `ADB devices`, `Estado ADB`, `Propiedades` y `Logcat`. Cada operación se lanza con una lista de argumentos, sin `shell=True`; el serial se valida contra una lista segura de caracteres y no existe un campo para comandos arbitrarios. La instalación puede solicitar autorización de `sudo` según la configuración gráfica del sistema.

## Fuentes de hardware

- [Repositorio oficial NiceMCU-32S-DEV_2.8IPS](https://github.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS)
- [Pinout oficial BoardConfig.h](https://raw.githubusercontent.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS/main/Factory_UI/BoardConfig.h)
- [Guía oficial de instalación y diagnóstico](https://raw.githubusercontent.com/NiceMCU-01/NiceMCU-32S-DEV_2.8IPS/main/Factory_UI/README.md)
