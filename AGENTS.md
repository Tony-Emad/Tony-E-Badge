# AGENTS.md — Tony E-Badge (BG02) Guide for AI Agents

This file provides hardware specifications, safety constraints, repository layout, and build/debug commands for AI coding agents (Codex, Claude Code, Cursor, Copilot, Antigravity, etc.).

## Project Overview

**Tony E-Badge** is an open-source (MIT) custom firmware project for the **RAYLAMON BG02** round touchscreen E-Badge (`LJ733_MB_V1.5`, JieLi `AC7076A6` / `AC707N` / `BR35`, factory firmware `V35922`). It keeps **SuperBand** iOS/Android BLE media-transfer compatibility while adding a 240×240 round LVGL UI, radial menu, Control Center shade, 16 built-in touch games, crash-safe A/B atomic flash storage, wireless BLE OTA updates (`qix rcsp-flash`), a Python BLE debug console, a portable C/WASM FitPro receiver core, and a standalone HTML browser simulator.

## Target Hardware & Safety Constraints

- **Verified target ONLY:** RAYLAMON BG02, PCB `LJ733_MB_V1.5`, factory firmware `V35922`.
- **SoC:** JieLi `AC7076A6` (`AC707N` / `BR35`, `pi32v2` architecture).
- **Flash:** 2 MiB internal SPI NOR (`0x856015`, chip key `0xB165`).
- **Display:** 240×240 round SPI LCD (`ST7789P3`).
- **Touch:** `CST816D` over hardware I²C0 (`PA6` SCL / `PA5` SDA).
- **Audio & Buttons:** Built-in Class-D speaker (no mic on `LJ733_MB_V1.5`), 2 physical ADC buttons on `PB7`.
- **Hard safety rule:** NEVER target or cross-flash 4 MiB E87 / DG01 builds or unverified BG02 revisions. Never assume a Bluetooth name alone identifies compatible hardware. Preserve the `AE00/AE01/AE02` RCSP OTA interface and 120 KiB loader staging window.

## Flash & Storage Layout

- **A/B atomic directory:** 8 KiB (`0x1A4000` / `0x1A5000`, `seq` + `CRC32`).
- **Media storage:** 208 KiB (`0x1A6000..0x1DA000`), up to 6 uploads (240×240 JPEG 4:4:4 or MJPG AVI).
- **Stack discipline:** JieLi `pi32v2` has tight per-task stack budgets; check `docs/BG02-STACK.md` before adding large stack locals in `firmware/bg02/tony_ui.h` or `tony_fitpro.h`.

## Repository Layout

- `firmware/bg02/` — BG02 firmware headers (`tony_ui.h`, `tony_fitpro.h`, `tony_wallpapers.h`), JieLi SDK integration patch (`tony-e-badge.patch`), `Dockerfile.bg02`, prebuilt `.ufw` releases, and build instructions (`firmware/bg02/README.md`). Note: proprietary JieLi SDK is NOT bundled.
- `firmware/fitpro/` — Portable C/WASM FitPro receiver core (`link.h`, `receiver.c`).
- `tools/tony_ble_debug.py` — Python 3.10+ (`bleak`) BLE debug console over characteristic `7E400005` (`stat`, `log`, `ota`, `reboot`, `clear`, etc.).
- `simulator/` — Standalone HTML/JS browser simulator sources (`app.js`, `shell.html`); the built page is `docs/index.html`, served by GitHub Pages.
- `docs/FLASHING.md` — Pre-flash build verification checklist, BLE OTA flashing steps, and post-flash test guide.
- `docs/PROTOCOL.md` — SuperBand FitPro BLE GATT services (`7E400001/2/3/4`, `180A`, `180F`, `AE00/1/2`, `7E400005`) and frame formats.
- `docs/BG02-STACK.md` — LLVM linker stack-frame audit for BG02.

## Common Commands

```bash
# BLE debug console (requires Python 3.10+ and bleak)
python3 -m pip install bleak
python3 tools/tony_ble_debug.py --cmd stat

# Host test for the BLE receiver and media storage (no badge needed)
cc -fsanitize=address,undefined -Itests/stubs tests/test_fitpro.c -o /tmp/test_fitpro && /tmp/test_fitpro

# Firmware build (inside Docker with user-supplied JieLi SDK — see firmware/bg02/README.md)
# Always verify SHA-256 and stack-frame limits before publishing a .ufw build.
```

## Notes for Edits

- If you edit `simulator/app.js`, make the same change in `docs/index.html` (it embeds that script).
- Never commit proprietary vendor SDKs, factory firmware dumps, or private signing keys.
