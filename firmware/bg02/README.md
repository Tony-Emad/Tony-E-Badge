# Tony E-Badge Firmware for BG02 (`LJ733_MB_V1.5`)

Experimental BLE OTA firmware (`.ufw`) and custom C source modules for the **RAYLAMON BG02** (`AC7076A6`, 240×240 round ST7789P3, CST816D touch, 2 MiB flash, factory `V35922`, chip key `0xB165`).

---

## v1.11.1 prerelease

Built for BG02 LJ733_MB_V1.5, V35922 layout, 2 MiB flash and chip key 0xB165. Verified to package, flash over BLE OTA (`qix rcsp-flash`), and boot on target hardware; full UI, media, audio, and battery endurance testing is ongoing. See the [pre-flash verification & flashing guide](../../docs/FLASHING.md) before installing.

- Reduced stack use in the LVGL task and BLE discovery callback. Both frame warnings cleared with the original compiler settings. The [stack review](../../docs/BG02-STACK.md) compares 45 previous warnings with 40 remaining warnings. Runtime headroom is unmeasured.
- Checked configuration records, FlashDB key lengths and RCSP attribute sizes. Reused JPEG workspace for blur and separated drawing scratch from input events.
- Added bounded scanner formatting and stopped decoding on failed media reads. Gallery refreshes no longer send a black background over direct JPEG output. AVI playback uses frame timing when available.
- Still photos release the maximum UI clock request after 1.5 seconds. Brightness is capped at 30% after 4 seconds and 10% after 10 seconds. Touch restores the selected brightness. Sleep remains at 20 seconds.
- Settings adjusts alert volume and previews a short tone. Volume resets on reboot. Speaker output, frame rate and battery life need hardware verification.
- Store up to six uploads in 208 KiB (`0x1A6000..0x1DA000`), allocated in 4 KiB blocks, with an **8 KiB A/B atomic directory** (`0x1A4000` / `0x1A5000`) protected by sequence numbers and CRC32. Writes always target the inactive slot first and verify readback; a power loss or flash write error automatically rolls back to the previous valid index without data loss. The shade shows the largest available contiguous upload. Full storage rejects new files. Select a photo or video and use the trash icon to free its space (or Format/reset if factory data is present, also available via BLE `clear`). Built-in images are protected.

## Prebuilt Firmware Download

| File                                                             | Target                                     | Size          | SHA-256                                                            |
| ---------------------------------------------------------------- | ------------------------------------------ | ------------- | ------------------------------------------------------------------ |
| [`tony-e-badge-bg02-v1.11.1.ufw`](tony-e-badge-bg02-v1.11.1.ufw) | BG02 (`LJ733_MB_V1.5`, `V35922`, `0xB165`) | `1,213,664` B | `33cda44f07f712b98b4dfb17f90392bcb7a22d9b88c7611140cc6de9ad0bca26` |

Verify the checksum before flashing:

```bash
shasum -a 256 firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
```

### Reference flash layout

- `PRCT`: `0x000000..0x0F9000` (`app.bin` = `982,400` B before packaging)
- `VM`: `0x0F9000..0x104000` (44 KiB)
- `MODE`: `0x104000..0x18D000`
- `RESFS`: `0x18D000..0x1FB000`
  - Tony E-Badge media store: `0x1A4000..0x1DA000` (8 KiB A/B atomic rollback directory at `0x1A4000`/`0x1A5000` and 208 KiB for up to 6 photos/videos)
  - RCSP OTA loader staging: `0x1DB000..0x1FB000` (**strictly preserved**, 120+ KiB)
- `EXIF / BTIF`: `0x1FD000..0x200000` (untouched)

---

## Flashing Over Bluetooth (BLE OTA)

> For the complete **pre-flash build verification checklist** (`shasum`, `inspect_bg02_ota.py`, stack/bounds checks), **macOS `EC-BADGE` discovery fallback**, and **post-flash testing checklist**, see **[`docs/FLASHING.md`](../../docs/FLASHING.md)**.

> ⚠️ **Before flashing:**
>
> 1. Disconnect the badge from the SuperBand phone app.
> 2. Delete existing photos/videos on the badge to leave maximum free `RESFS` space for the 68 KiB OTA loader.
> 3. Ensure battery is above **50%** and keep the badge close to your computer.
> 4. **Never** flash this image onto a 4 MiB badge (`E87` / `DG01`) or a different chip key.

### Prerequisites (`qix` CLI)

Install the `qix` BLE flashing tool from [DonutCatDev/jieli-ble-badge-research](https://github.com/DonutCatDev/jieli-ble-badge-research) (Python 3.10+):

```bash
git clone https://github.com/DonutCatDev/jieli-ble-badge-research.git
python3 -m pip install -e jieli-ble-badge-research/tools/qix-ble
```

### Flash Steps

1. Verify your badge is reachable and matches `V35922` (read-only check):
   ```bash
   qix scan
   ```
2. Flash over RCSP BLE (`AE00`):
   ```bash
   qix rcsp-flash <ADDRESS> firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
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
- [`tony_wallpapers.h`](tony_wallpapers.h) — Built-in 240×240 wallpaper assets embedded directly in flash.
- [`tony-e-badge.patch`](tony-e-badge.patch) — 19-file SDK integration patch that wires `Tony E-Badge` into the JieLi `AC707N` SDK without bundling the proprietary SDK itself.
- [`Dockerfile.bg02`](Dockerfile.bg02) — `linux/amd64` Ubuntu 22.04 build container (works on Linux and Apple Silicon macOS via Colima + Rosetta 2).

---

## Building from Source (Docker)

Because the proprietary JieLi `AC707N` SDK is not bundled in this repository, source builds use the upstream [jieli-ble-badge-research](https://github.com/DonutCatDev/jieli-ble-badge-research) workspace and apply the Tony E-Badge modules and patch on top:

```bash
# 1. Build the linux/amd64 container image
docker build --platform linux/amd64 -f firmware/bg02/Dockerfile.bg02 -t tony-bg02-build .

# 2. Clone the build workspace & initialize the JieLi SDK
git clone --recursive https://github.com/DonutCatDev/jieli-ble-badge-research.git fw
cd fw
git checkout 81c59e3b6b4efc82c1a7fa5f18ea223cc6f7235a
git submodule update --init --recursive
./scripts/setup-badge-build.sh

# 3. Copy Tony E-Badge headers and apply the 19-file SDK patch
SDK=tools/community-re/jieli-sdks/e_badge_707_sdk_200
cp ../firmware/bg02/tony_*.h "$SDK/SDK/apps/common/ui/lvgl_v8/"
git -C "$SDK" apply "$(pwd)/../firmware/bg02/tony-e-badge.patch"

# The upstream build guard expects the entire patch to reverse cleanly.
# Regenerate that local guard patch from the combined SDK tree in this fresh checkout.
git -C "$SDK" diff --binary HEAD > patches/badge/badge-menu.patch

# 4. Compile & package the BG02 BLE OTA image inside Docker
docker run --rm --platform linux/amd64 -v "$(pwd):/work" -v /opt/jieli:/opt/jieli tony-bg02-build \
  bash -lc './scripts/build-badge-fw.sh --board bg02 --chipkey b165 --ota --bg02-directory firmware/bg02-v35922-resfs.bin'
```
