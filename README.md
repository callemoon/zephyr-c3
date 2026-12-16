# zephyr-c3

Basic Zephyr project for the ESP32-C3. The app blinks an LED on GPIO4 every 500 ms, outputs a 1 kHz 50% PWM signal on GPIO5, connects to Wi-Fi (WPA2-PSK with DHCP) and logs `tick` and the IP address over USB serial.

## Hardware

- ESP32-C3FH4 with USB-C connected directly to the chip's USB serial/JTAG (shows up as a COM port, VID 303A, PID 1001).
- LED1 with R8 (680 Ω) between GPIO4 and GND, i.e. active high.
- GPIO5 outputs a configurable PWM signal.
- JSN-SR04T uses GPIO6 for trigger and GPIO7 for echo.
- The `esp32c3_devkitm` board profile is used because there is no custom board definition. It is sufficient for this app.
- The CPU runs at 80 MHz.

## Structure

| File | Contents |
| --- | --- |
| `app/west.yml` | West manifest: Zephyr v4.5.0 and only the modules `cmsis`, `hal_espressif`, `mbedtls`, `tf-psa-crypto` and `picolibc` |
| `app/CMakeLists.txt`, `app/prj.conf` | Build settings (logging, GPIO, networking, Wi-Fi) |
| `app/Kconfig`, `app/wifi.conf.example` | Kconfig options `APP_WIFI_SSID` and `APP_WIFI_PSK` and a template for them |
| `app/wifi.conf` | Your Wi-Fi credentials (listed in `.gitignore`, created locally) |
| `app/app.overlay` | Devicetree: `led0` on `gpio0` pin 4, PWM on GPIO5, JSN-SR04T on GPIO6/7, Wi-Fi enabled, console and shell on `usb_serial` |
| `app/src/main.c` | Toggles the LED every 500 ms, controls the GPIO5 PWM, measures distance with the JSN-SR04T, connects to Wi-Fi with reconnection and logs the IP address |
| `env.ps1` | Sets up PATH, venv, `ZEPHYR_BASE` and SDK paths (PowerShell) |

The repo is a west workspace: `app/` is the manifest directory. `zephyr/`, `modules/`, `tools/`, `build/` and `.venv/` are fetched or generated locally and are listed in `.gitignore`.

## Installation (Windows)

1. Install tools:
   ```powershell
   winget install Kitware.CMake Ninja-build.Ninja oss-winget.dtc Git.Git Python.Python.3.12
   ```
   The build has been tested with Python 3.14.2.
2. Create the venv and fetch Zephyr:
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
3. Install Zephyr SDK 1.0.1 with the RISC-V toolchain into `tools\zephyr-sdk-1.0.1`.
   `west sdk install` did not work with CMake 4.x. Instead, download `zephyr-sdk-1.0.1_windows-x86_64_minimal.7z` and `toolchain_gnu_windows-x86_64_riscv64-zephyr-elf.7z` from [sdk-ng v1.0.1](https://github.com/zephyrproject-rtos/sdk-ng/releases/tag/v1.0.1), extract them with `py7zr` and move the extracted `riscv64-zephyr-elf` directory to `zephyr-sdk-1.0.1\gnu\riscv64-zephyr-elf`.

## Build and flash

```powershell
. .\env.ps1
west build -b esp32c3_devkitm app
west flash --esp-device COM55
```

`env.ps1` adds `.PY` to `PATHEXT`. This is needed for `west flash` to find `esptool.py` on Windows.

Replace `COM55` with the board's port. The log is read on the same port at 115200 baud, for example in any serial terminal.
CPU load is logged every five seconds as the fraction of time spent outside idle.

## Wi-Fi

Copy `app/wifi.conf.example` to `app/wifi.conf` and fill in the SSID and password. The file is added to the build automatically if it exists and is listed in `.gitignore`. `west blobs fetch hal_espressif` must have been run (Espressif's Wi-Fi libraries are binary blobs).

After changing `wifi.conf`, the build must be redone with `west build -p always`.

## Customization

- Different LED pin or polarity: change `gpios` in `app/app.overlay` (`GPIO_ACTIVE_HIGH` or `GPIO_ACTIVE_LOW`).
- Console on UART0 instead of USB: remove the `chosen` block in the overlay.
- Set GPIO5 PWM over the USB serial shell with `pwm5 <frequency_hz> <duty_percent>`, for example `pwm5 1000 50`.
- Measure distance over the shell with `distance`. The JSN-SR04T uses the Zephyr HC-SR04 driver, which supports its trigger/echo interface.

Power the JSN-SR04T from its rated supply and connect its ground to the ESP32-C3 ground. Its Echo output can be 5 V; use a level shifter or voltage divider so GPIO7 never receives more than 3.3 V. Trigger is GPIO6. GPIO6/GPIO7 can be changed in `app/app.overlay` to match your wiring.

## Status

Build, flashing and Wi-Fi have been tested on an ESP32-C3 (revision v0.4). The board connects to the network, gets an IP address via DHCP and the log is shown on the COM port. The connection is retried every 5 seconds if it fails or drops.
