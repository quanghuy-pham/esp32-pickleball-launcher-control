# ESP32-Based Pickleball Launcher Control System

![ESP32](https://img.shields.io/badge/ESP32-Embedded-E7352C)
![Motor control](https://img.shields.io/badge/PWM-Motor%20Control-00599C)
![KiCad](https://img.shields.io/badge/KiCad-Schematic-314CB6)
[![MIT](https://img.shields.io/badge/License-MIT-555555)](LICENSE)

Embedded firmware, a browser-based control station and a wiring design for a pickleball launcher. The project controls three DC motors and an angle-adjustment stepper, and records shot settings for subsequent trajectory experiments.

<p align="center">
  <img src="hardware/so-do-dau-noi-truc-quan.png" width="90%" alt="Launcher wiring concept">
</p>

## System architecture

```mermaid
flowchart LR
    A["Offline Web App"] -->|"USB, BLE, Wi-Fi"| B["ESP32 common command parser"]
    B --> C["Motor state and ramp logic"]
    C --> D["BTS7960 DC drivers"]
    C --> E["TB6600 stepper driver"]
    B -->|"Telemetry"| A
    A --> F["Shot records / CSV"]
```

## Engineering highlights

- **Motor control:** three DC PWM outputs, speed ramping, feeder direction, dual-wheel launch presets, stepper acceleration, homing reference and relative/absolute steps.
- **Communication:** shared text protocol across USB, BLE and Wi-Fi HTTP. Optional Bluetooth Classic SPP supports the legacy Android controller.
- **Offline interface:** one self-contained HTML app, served by the ESP32 or opened locally, with manual controls, presets, command feedback, simulated mode and data exports.
- **Data collection:** shot settings, angle/step position, optional measured landing distance and JSON/CSV backup. Simulated records are marked explicitly.
- **Software safety:** inactivity stopping, command validation, state synchronization on connection, output limits and movement-aware capture gating.

The KiCad files provide the electrical schematic and wiring proposal. A fabricated PCB is outside the present scope.

## Quick start

Open [the web app](app/MayBanBong_App.html) locally in Chrome or Edge and choose the simulation mode to explore the interface without hardware. For hardware use:

1. Install the Espressif ESP32 board support package and FastAccelStepper (original manual used 0.34.0).
2. Open `firmware/MayBanBong_ESP32/MayBanBong_ESP32.ino` in Arduino IDE, select ESP32 Dev Module and a partition with sufficient application space.
3. Review `config.h`, motor polarity, current ratings, power distribution and the actual TB6600 microstep configuration.
4. Connect over USB serial (115200), BLE or the local ESP32 Wi-Fi network. The bundled application is served at 192.168.4.1.
5. Verify controls with a safe low-power setup. Use a hardware emergency stop for a production system.

After editing the HTML, regenerate the embedded app from the repository root:

```bash
python3 tools/build_webapp.py
```

## Repository layout

| Path | Content |
| --- | --- |
| `firmware/MayBanBong_ESP32/` | v3.2 firmware and embedded web app |
| `app/` | Offline browser control station |
| `hardware/` | KiCad schematics and wiring figures |
| `legacy_android/` | Earlier Android SPP controller |
| `legacy_firmware/`, `legacy_web/` | Earlier controller and collection interface |
| `sample_data/` | One labeled simulated shot record |
| `docs/` | Methodology, original operating manual and wiring plan |

## Validation and limitations

The original v3 manual reports compilation on ESP32 Arduino cores 3.3.12 and 2.0.17, 54 firmware logic tests and 63 Chromium tests with a simulated ESP32. Test source and logs are not included in the recovered package, so these historical results have not been independently reproduced. The manual explicitly states that real-motor, driver, BLE and Wi-Fi validation remained pending. The CSV provided here is a simulated example with no measured landing distance.

DC percentage values represent software PWM commands, not calibrated motor RPM or ball speed. Stepper position is an open-loop pulse count. Actual position and launch repeatability require physical calibration. This is a launcher controller prototype and data-collection interface.

## References

- [Espressif Arduino ESP32](https://github.com/espressif/arduino-esp32)
- [FastAccelStepper](https://github.com/gin66/FastAccelStepper)
- [KiCad](https://www.kicad.org/)

## Author

**Pham Quang Huy** — Hanoi University of Science and Technology (HUST)  
[GitHub](https://github.com/quanghuy-pham)

Licensed under the [MIT License](LICENSE).
