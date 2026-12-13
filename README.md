# zephyr-c3

Grundläggande Zephyr-projekt för ESP32-C3. Appen blinkar en LED på GPIO4 varje 500 ms, kopplar upp sig mot Wi-Fi (WPA2-PSK med DHCP) och loggar `tick` och IP-adressen över USB-serial.

## Hårdvara

- ESP32-C3FH4 med USB-C direkt mot chippets USB-serial/JTAG (visas som en COM-port, VID 303A, PID 1001).
- LED1 med R8 (680 Ω) mellan GPIO4 och GND, alltså aktiv hög.
- Kortprofilen `esp32c3_devkitm` används eftersom ingen egen board-definition finns. Den räcker för den här appen.

## Struktur

| Fil | Innehåll |
| --- | --- |
| `app/west.yml` | West-manifest: Zephyr v4.1.0 och bara modulerna `cmsis`, `hal_espressif`, `mbedtls` och `picolibc` |
| `app/CMakeLists.txt`, `app/prj.conf` | Bygginställningar (logg, GPIO, nätverk, Wi-Fi) |
| `app/Kconfig`, `app/wifi.conf.example` | Kconfig-alternativ `APP_WIFI_SSID` och `APP_WIFI_PSK` samt mall för dem |
| `app/wifi.conf` | Dina Wi-Fi-uppgifter (finns i `.gitignore`, skapas lokalt) |
| `app/app.overlay` | Devicetree: `led0` på `gpio0` pin 4, Wi-Fi påslaget, konsol och shell på `usb_serial` |
| `app/src/main.c` | Växlar LED:en var 500:e ms, ansluter till Wi-Fi med återanslutning och loggar IP-adressen |
| `env.ps1` | Sätter upp PATH, venv, `ZEPHYR_BASE` och SDK-sökvägar (PowerShell) |

Repot är ett west-workspace: `app/` är manifest-katalogen. `zephyr/`, `modules/`, `tools/`, `build/` och `.venv/` hämtas eller genereras lokalt och ligger i `.gitignore`.

## Installation (Windows)

1. Installera verktyg:
   ```powershell
   winget install Kitware.CMake Ninja-build.Ninja oss-winget.dtc Git.Git Python.Python.3.12
   ```
   Bygget har provats med Python 3.14.2.
2. Skapa venv och hämta Zephyr:
   ```powershell
   python -m venv .venv
   .\.venv\Scripts\Activate.ps1
   pip install west esptool py7zr
   west init -l app
   west update --narrow -o=--depth=1
   west zephyr-export
   pip install -r zephyr\scripts\requirements-base.txt
   west blobs fetch hal_espressif
   ```
3. Installera Zephyr SDK 0.17.0 med RISC-V-toolchain till `tools\zephyr-sdk-0.17.0`.
   `west sdk install` fungerade inte med CMake 4.x. Hämta i stället `zephyr-sdk-0.17.0_windows-x86_64_minimal.7z` och `toolchain_windows-x86_64_riscv64-zephyr-elf.7z` från [sdk-ng v0.17.0](https://github.com/zephyrproject-rtos/sdk-ng/releases/tag/v0.17.0), packa upp dem med `py7zr` och flytta `riscv64-zephyr-elf` in i `zephyr-sdk-0.17.0`.

## Bygga och flasha

```powershell
. .\env.ps1
west build -b esp32c3_devkitm app
west flash --esp-device COM55
```

`env.ps1` lägger `.PY` i `PATHEXT`. Det behövs för att `west flash` ska hitta `esptool.py` på Windows.

Byt `COM55` mot kortets port. Loggen läses på samma port med 115200 baud, till exempel i valfri seriell terminal.

## Wi-Fi

Kopiera `app/wifi.conf.example` till `app/wifi.conf` och fyll i SSID och lösenord. Filen läggs automatiskt till i bygget om den finns och ligger i `.gitignore`. `west blobs fetch hal_espressif` måste ha körts (Espressifs Wi-Fi-bibliotek är binärblobbar).

Efter en ändring av `wifi.conf` behöver bygget göras om med `west build -p always`.

## Anpassa

- Annan LED-pin eller polaritet: ändra `gpios` i `app/app.overlay` (`GPIO_ACTIVE_HIGH` eller `GPIO_ACTIVE_LOW`).
- Konsol på UART0 i stället för USB: ta bort `chosen`-blocket i overlayen.

## Status

Bygget, flashningen och Wi-Fi är provade på ett ESP32-C3 (revision v0.4). Kortet kopplar upp sig mot nätverket, får IP-adress via DHCP och loggen visas på COM-porten. Anslutningen försöker igen var 5:e sekund om den misslyckas eller bryts.
