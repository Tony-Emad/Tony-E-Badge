# Tony E-Badge Firmware for BG02 (`LJ733_MB_V1.5`)

Ready-to-flash BLE OTA firmware (`.ufw`) and custom C source modules for the **RAYLAMON BG02** (`AC7076A6`, 240×240 round ST7789P3, CST816D touch, 2 MiB flash, factory `V35922`, chip key `0xB165`).

---

## Prebuilt Firmware Download

| File | Target | Size | SHA-256 |
|---|---|---|---|
| [`tony-e-badge-bg02-v1.ufw`](tony-e-badge-bg02-v1.ufw) | BG02 (`LJ733_MB_V1.5`, `V35922`, `0xB165`) | `1,193,184` B | `05315e7a48587d1ee4d1a69b05c28667ffa88fea27d74bead39fb0879ed20919` |

### Verified Flash Geometry
- `PRCT`: `0x000000..0x0F9000` (`app.bin` = `962,624` B, 56 KiB headroom)
- `VM`: `0x0F9000..0x104000` (44 KiB)
- `MODE`: `0x104000..0x18D000`
- `RESFS`: `0x18D000..0x1FB000`
  - Tony E-Badge media store: `0x1A4000..0x1DA000` (216 KiB, up to 6 photos/videos)
  - RCSP OTA loader staging: `0x1DB000..0x1FB000` (**strictly preserved**, 120+ KiB)
- `EXIF / BTIF`: `0x1FD000..0x200000` (untouched)

---

## Flashing Over Bluetooth (BLE OTA)

> ⚠️ **Before flashing:**
> 1. Disconnect the badge from the SuperBand phone app.
> 2. Delete existing photos/videos on the badge to leave maximum free `RESFS` space for the 68 KiB OTA loader.
> 3. Ensure battery is above **50%** and keep the badge close to your computer.
> 4. **Never** flash this image onto a 4 MiB badge (`E87` / `DG01`) or a different chip key.

1. Verify your badge is reachable and matches `V35922` (read-only check):
   ```bash
   qix scan
   ```
2. Flash over RCSP BLE (`AE00`):
   ```bash
   qix rcsp-flash <ADDRESS> firmware/bg02/tony-e-badge-bg02-v1.ufw
   ```
3. To flash future updates after installing `Tony E-Badge`:
   - Swipe down from the top (Status Shade) → tap **Update**, or open **Radial Menu → Update** (`BG02 UPDATE`), or send `ota` over the BLE Debug Console.

---

## Wireless BLE Debug Console (`7E400005`)

`Tony E-Badge` includes a built-in wireless BLE debug console on characteristic `7E400005-B5A3-F393-E0A9-E50E24DCCA9D`:

```bash
pip install bleak
python3 ../../tools/tony_ble_debug.py
```

Available commands:
- `stat` — live battery %, mV, LVGL heap free/usage, flash media count & free KiB
- `log` — dump the 512-byte circular event log
- `ota` — switch the badge into `BG02 UPDATE` (`AE00` RCSP) mode remotely
- `page <0-11>` — jump to a UI screen remotely
- `clear` — clear stored photos/videos (`0x1A4000..0x1DA000` only)
- `reboot` — soft reboot

---

## Source Files Included

- [`tony_fitpro.h`](tony_fitpro.h) — SuperBand FitPro BLE receiver (`7E400001..4`), safe flash media store (`0x1A4000..0x1DA000`), direct-to-LCD `tjpgd` JPEG 4:4:4 & MJPG AVI renderer, and `7E400005` BLE Debug Console.
- [`tony_ui.h`](tony_ui.h) — LVGL v8 240×240 round UI: full-bleed Gallery, Radial Menu, Pull-Down Status Shade, 8 Touch Games, Slideshow, Flashlight, Ambient Light, Settings, Power menu, and `BG02 UPDATE` hook.
- [`tony-e-badge.patch`](tony-e-badge.patch) — Clean 7-file SDK integration patch (`multi_protocol_main.c`, `ble_rcsp_adv.c`, `ble_rcsp_server.c`, `lvgl_main.c`, `lv_conf.h`, `tjpgdcnf.h`, `lock_wallpaper.h`) that wires `Tony E-Badge` into the JieLi `AC707N` SDK without bundling the proprietary SDK itself.
- [`Dockerfile.bg02`](Dockerfile.bg02) — `linux/amd64` Ubuntu 22.04 build container (works on Linux and Apple Silicon macOS via Colima + Rosetta 2).
