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
  - Gallery viewer (swipe left/right through uploaded photos and videos)
  - Radial menu: **Gallery · Slideshow · Flashlight · Light · Delete · Settings · Update · Power off**
  - Physical button controls & CST816D capacitive touch support
- **Wireless BLE OTA Updates**
  - Preserves the `AE00/AE01/AE02` RCSP OTA interface and 120 KiB loader staging window so new versions of **Tony E-Badge** can be flashed over Bluetooth.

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

- `firmware/` — Custom `Tony E-Badge` firmware source, FitPro receiver core, and build/packaging scripts
- `simulator/` — Standalone browser/Android BLE peripheral simulator for testing SuperBand compatibility without touching badge hardware
- `docs/` — [BLE & FitPro Protocol](docs/PROTOCOL.md), hardware notes, and build/flashing guides
- `.github/ISSUE_TEMPLATE/` — Templates for asking questions, reporting bugs, or sharing hardware compatibility results

---

## Building on macOS (Apple Silicon) or Linux

The JieLi `pi32v2` compiler and post-build tools run on `Linux x86-64`. On Apple Silicon Macs, builds run inside a `linux/amd64` Docker container (via Colima + Rosetta 2) with zero Windows VM required.

Detailed build and BLE OTA flashing instructions will be updated here once the first verified `Tony E-Badge` `.ufw` build is finalized.

---

## Questions & Support

Have a question about BG02 hardware, SuperBand compatibility, or building `Tony E-Badge`?
Open an issue using the **[Ask a Question](https://github.com/Tony-Emad/Tony-E-Badge/issues/new?template=question.yml)** template!

---

## License

MIT License — see [LICENSE](LICENSE). Proprietary vendor SDKs and factory firmware dumps are **not** included in this repository.
