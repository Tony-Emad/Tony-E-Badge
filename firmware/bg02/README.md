# Tony E-Badge Firmware for BG02 (`LJ733_MB_V1.5`)

Experimental BLE OTA firmware (`.ufw`) and custom C source modules for the **RAYLAMON BG02** (`AC7076A6`, 240×240 round ST7789P3, CST816D touch, 2 MiB flash, factory `V35922`, chip key `0xB165`).

---

## v1.11.4 (test build, not yet confirmed on hardware)

- **Update screen:** the Bluetooth restart no longer runs inside the touch handler, and the screen has a touch **Back** button.
- **Settings are saved:** brightness, screen timeout and Auto Lock survive a restart.
- **Clock** keeps running between phone syncs.
- **Games:** dragging right no longer quits a game; `×` returns to the previous page.
- **Security:** firmware updates are accepted only on the Update screen; `ota`, `clear` and `reboot` need Settings open on the badge.
- **Transfers:** fixed a race between a timed-out transfer and new data arriving.
- **Sleep:** every wake fully resets the panel again; the faster wake could leave the screen black until a restart.

## v1.11.1

Built for BG02 LJ733_MB_V1.5, V35922 layout, 2 MiB flash and chip key 0xB165. Verified to package, flash over BLE OTA (`qix rcsp-flash`), and boot on target hardware; full UI, media, audio, and battery endurance testing is ongoing. See the [pre-flash verification & flashing guide](../../docs/FLASHING.md) before installing.

- **Display, Wake & Touch Polish:** Ping-pong double-buffered DMA JPEG strips overlap CPU decode with SPI transfer. Backlight-synchronized wake and photo swaps eliminate half-old/half-new tearing. Swipe and screen-switch guards (`lv_indev_wait_release` + debounce) prevent accidental taps when opening the shade or swiping photos.
- **Control Center Shade & Card-Based Settings:** Redesigned pull-down shade with clock, dynamic battery bar, live BLE status (`Linked` / `On` / `Off`), free storage, and 2×2 quick tiles (**BLE On/Off**, Brightness, Settings, OTA). Redesigned Settings with stepped `-`/`+` Brightness and Alert Volume cards (with level bars), BLE toggle, Screen Timeout (`Always` / `20s` / `60s` / `5m`), **Auto Lock** (`Lock` / `Lock On` — locks Home touchscreen after 10s idle with on-screen lock hint and live progress loader while holding the physical Home button 1.5s to unlock), OTA, and Power.
- **16 Touch Games (4 pages × 4):** Added **Neon Pong**, **Target Rush**, **Core Shield** (360° round-screen defense), **Jump Run** (endless runner with double-jump), **Ice Climber** (Icy Tower-style platform climber), **Laser Tunnel**, **Meteor Blast** (auto-fire space shooter), and **Gravity Flip** alongside the original 8 games; locked game physics to a steady 33 FPS, added smooth continuous finger drag (`LV_EVENT_PRESSING`), wave respawn + angle bounce in Brick Breaker, an in-game exit (`×`) button, and a custom drawn **Gamepad** icon in the Radial Menu.
- **Audio & Battery Savings:** Crisp 2.2 kHz tone preview plays on every `+`/`-` volume press (note: BG02 `LJ733_MB_V1.5` has a Class-D speaker and no microphone). Configurable screen timeout in Settings (**Always On** default on the Home photo, or `20s` / `60s` / `5m` auto-sleep), 50% default brightness, slower idle/sleep polling (CPU 30 ms on idle Home, touch 150 ms in sleep), 500 ms BLE advertising in sleep, automatic soft power-off after 20 min asleep (unplugged & disconnected), plus manual BLE On/Off toggle.
- **A/B Atomic Flash Storage:** Store up to six uploads in 208 KiB (`0x1A6000..0x1DA000`), allocated in 4 KiB blocks, with an **8 KiB A/B atomic directory** (`0x1A4000` / `0x1A5000`) protected by sequence numbers and CRC32. Writes always target the inactive slot first and verify readback; a power loss or flash write error automatically rolls back to the previous valid index without data loss. Includes explicit **Format** recovery in the Delete screen and BLE `clear` command. Built-in images are protected.
- **Stack & Memory Hardening:** Reduced stack use in the LVGL task, BLE discovery callback, and config/rendering helpers ([stack review](../../docs/BG02-STACK.md): 45 → 40 linker frame warnings). Checked configuration records, FlashDB key lengths, and RCSP attribute sizes.

## Prebuilt Firmware Download

| File                                                             | Target                                     | Size          | SHA-256                                                            |
| ---------------------------------------------------------------- | ------------------------------------------ | ------------- | ------------------------------------------------------------------ |
| [`tony-e-badge-bg02-v1.11.1.ufw`](tony-e-badge-bg02-v1.11.1.ufw) | BG02 (`LJ733_MB_V1.5`, `V35922`, `0xB165`) | `1,221,856` B | `780a8419290b0701c52219bf00f83eb3a3cea4bee7b07a6707c8123165d993db` |
| [`tony-e-badge-bg02-v1.11.4.ufw`](tony-e-badge-bg02-v1.11.4.ufw) (test build) | BG02 (`LJ733_MB_V1.5`, `V35922`, `0xB165`) | `1,221,856` B | `509b1d1e31b26bdcd7b22a25146497fa9bf22dfe987a6267683a947a6dd39d14` |

Verify the checksum before flashing:

```bash
shasum -a 256 firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
```

### Reference flash layout

- `PRCT`: `0x000000..0x0F9000` (`app.bin` = `989,664` B before packaging)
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
   - Swipe down from the top (Status Shade) → tap **Update**, or open **Radial Menu → Update** (`BG02 UPDATE`), or open Settings on the badge and send `ota` over the BLE Debug Console.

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
- `ota` — switch the badge into `BG02 UPDATE` (`AE00` RCSP) mode remotely (needs Settings open, see below)
- `page <0-11>` — jump to a UI screen remotely (from v1.11.4, `page 9`, Settings, is refused)
- `clear` — clear stored photos/videos (`0x1A4000..0x1DA000` only)
- `reboot` — soft reboot

From v1.11.4, `ota`, `clear` and `reboot` work only while **Settings** is open on the badge itself, so a nearby stranger cannot run them.

---

## Source Files Included

- [`tony_fitpro.h`](tony_fitpro.h) — SuperBand FitPro BLE receiver (`7E400001..4`), A/B atomic CRC32 flash media store (`0x1A4000..0x1DA000`), ping-pong DMA `tjpgd` JPEG 4:4:4 & MJPG AVI renderer, and `7E400005` BLE Debug Console.
- [`tony_ui.h`](tony_ui.h) — LVGL v8 240×240 round UI: full-bleed Gallery, frosted-blur Radial Menu with custom Gamepad icon, Control Center Status Shade, 16 Touch Games (4 pages), Slideshow, Flashlight, Ambient Light, Card-Based Settings (Brightness, Volume, BLE On/Off), Power menu, and `BG02 UPDATE` hook.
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
