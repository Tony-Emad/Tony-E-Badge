# Tony E-Badge

Custom firmware, BLE protocol core, and standalone simulator for the **BG02** (`LJ733_MB_V1.5`, AC7076A6, 240×240 round display, 2 MiB flash) e-badge — designed to stay **fully compatible with the official SuperBand iOS/Android app** (photo push, video/GIF push, clock sync, Find equipment) while running a clean, custom **`Tony E-Badge`** interface with built-in wireless BLE OTA updates.

---

## Features

- **SuperBand App Compatibility (iOS & Android)**
  - BLE discovery (`LJ733_V1_BadgeOK`, company `0xAA01`, UART `7E400001/2/3/4`, DIS `180A`, Battery `180F`)
  - **Single image push** (240×240 JPEG 4:4:4)
  - **Video / GIF push** (240×240 MJPG AVI) with automatic chunk-retry recovery
  - **Clock sync**, **Find equipment**, active dial info & storage telemetry
- **Tony E-Badge UI (240×240 Round Display)**
  - Clean full-bleed photo & video gallery (no text over photos; swipe left/right to browse, tap for menu)
  - **Pull-Down Status Shade** (swipe down from top for clock, battery %, BLE status, free space & quick Update/Settings)
  - Frosted-glass Radial Menu: **Games · Slideshow · Flashlight · Light · Delete · Settings · Update · Power**
  - **8 Built-in Touch Games:** Balloon Pop, Tower Stack, Flappy Dot, Catch Stars, Color Ring, Brick Breaker, Whack-a-Mole, Space Dodge
  - Real Power button hold behavior (short press sleep/wake, hold for Restart / Power Off menu)
- **Wireless BLE OTA & BLE Debug Console**
  - Preserves the `AE00/AE01/AE02` RCSP OTA interface and 120 KiB loader staging window so new versions of **Tony E-Badge** can be flashed over Bluetooth.
  - Built-in **BLE Debug Console** (`7E400005`) + Mac/Linux/Windows CLI [`tools/tony_ble_debug.py`](tools/tony_ble_debug.py) for live logs, battery/heap telemetry, and remote `ota`/`reboot`/`stat` commands.

---

## Target Hardware

| Component | Specification |
|---|---|
| Model / Revision | RAYLAMON BG02 (`LJ733_MB_V1.5`, factory `V35922`) |
| SoC | JieLi AC7076A6 (`AC707N` / `BR35`, `pi32v2`) |
| Flash | 2 MiB internal SPI NOR (`0x856015`, chip key `0xB165`) |
| Display | 240×240 round SPI LCD (`ST7789P3`) |
| Touch | CST816D over hardware I²C0 (`PA6` SCL / `PA5` SDA) |
| Buttons | 2 physical ADC buttons on `PB7` |

> ⚠️ **Important:** Do **not** flash images built for 4 MiB badges (`E87`, `DG01`) onto a 2 MiB `BG02`. Always check your hardware revision (`LJ733_MB_V1.5`) before flashing. See [DISCLAIMER.md](DISCLAIMER.md).

---

## Repository Layout

- `firmware/bg02/` — **Downloadable BLE OTA firmware** ([`tony-e-badge-bg02-v1.ufw`](firmware/bg02/tony-e-badge-bg02-v1.ufw)), custom C source (`tony_fitpro.h`, `tony_ui.h`), `Dockerfile.bg02`, and [flashing guide](firmware/bg02/README.md)
- `firmware/fitpro/` — Portable C/WASM FitPro receiver core
- `tools/` — Wireless BLE Debug Console ([`tony_ble_debug.py`](tools/tony_ble_debug.py))
- `simulator/` — Standalone browser/Android simulator ([`Tony-E-Badge.html`](simulator/Tony-E-Badge.html)) for testing the UI, 8 games, Pull-Down Shade, and SuperBand protocol without hardware
- `docs/` — [BLE & FitPro Protocol](docs/PROTOCOL.md)
- `.github/ISSUE_TEMPLATE/` — Templates for asking questions, reporting bugs, or sharing hardware compatibility results

---

## Download, Flash & Debug

See [`firmware/bg02/README.md`](firmware/bg02/README.md) for the prebuilt `tony-e-badge-bg02-v1.ufw` checksum, BLE OTA flashing steps, wireless BLE debugging (`tools/tony_ble_debug.py`), and Docker build setup on macOS (Apple Silicon) or Linux.

---

## Questions & Support

Have a question about BG02 hardware, SuperBand compatibility, or building `Tony E-Badge`?
Open an issue using the **[Ask a Question](https://github.com/Tony-Emad/Tony-E-Badge/issues/new?template=question.yml)** template!

---

## License

MIT License — see [LICENSE](LICENSE). Proprietary vendor SDKs and factory firmware dumps are **not** included in this repository.
