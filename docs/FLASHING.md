# BG02 Pre-Flash Verification & BLE OTA Flashing Guide

This guide is for contributors and users who want to **verify a Tony E-Badge firmware build before flashing** and **safely flash it over Bluetooth (BLE OTA)** onto a **RAYLAMON BG02** (`LJ733_MB_V1.5`, `AC7076A6`, 2 MiB flash, factory `V35922`, chip key `0xB165`).

---

## 1. Pre-Flash Build Verification (For Contributors & Developers)

Before flashing a newly built or downloaded `.ufw` image onto hardware, run through every check below.

### 1.1 Verify file size and SHA-256 checksum
```bash
ls -l firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
shasum -a 256 firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
```
Confirm the hash matches the table in [`firmware/bg02/README.md`](../firmware/bg02/README.md).

### 1.2 Verify flash geometry and OTA loader headroom
From the upstream `jieli-ble-badge-research` build workspace (`fw/`), run the package layout inspector:
```bash
python3 scripts/inspect_bg02_ota.py --package-only /path/to/tony-e-badge-bg02-v1.11.1.ufw
```
Verify **all** of the following in its output:
- `BG02 geometry OK — matches the reference layout`
- `PRCT`: `off=0x00000000 len=0x000f9000` (`app.bin` must fit comfortably below `0x0F9000` so it never collides with `VM`)
- `VM`: `off=0x000f9000 len=0x0000b000` (44 KiB)
- `MODE`: `off=0x00104000 len=0x00089000`
- `RESFS`: `off=0x0018d000 len=0x0006e000`
- `EXIF`: `off=0x001fd000 len=0x00001000` and `BTIF`: `off=0x001fe000 len=0x00001000`
- `ble_app_ota.bin` (~68 KiB) reports: `Loader fits both nominal limits.`

### 1.3 Verify firmware safety invariants (if you modified C code)
- **Flash write bounds (`firmware/bg02/tony_fitpro.h`):**
  - A/B atomic directory slots: `0x1A4000` (Slot A) and `0x1A5000` (Slot B), protected by `seq` + `CRC32`.
  - Media storage: `0x1A6000..0x1DA000` (208 KiB, 52 sectors).
  - RCSP OTA loader staging (`0x1DB000..0x1FB000`) and `EXIF`/`BTIF` (`0x1FD000..0x200000`) must **never** be erased or written.
- **Compiler & stack frame warnings:**
  - Confirm `lvgl_main.c` (including `tony_fitpro.h` and `tony_ui.h`) builds with zero errors and no new linker stack-frame warnings (see [`docs/BG02-STACK.md`](BG02-STACK.md)).
- **OTA recovery entry points:**
  - Confirm `BG02 UPDATE` (`AE00` RCSP) stays reachable via Status Shade → **Update**, Settings → **Update (OTA)**, and BLE Debug Console (`7E400005` → `ota`).

---

## 2. Pre-Flash Hardware Checklist (On the Badge)

> [!CAUTION]
> **Never** flash a BG02 2 MiB (`0xB165`) image onto a 4 MiB badge (`E87` / `DG01`) or a different chip key. Wireless rollback to stock firmware is not possible without a wired SPI backup.

Before starting the flash:
1. **Battery > 50%** (and keep the badge within ~30 cm of your computer).
2. **Disconnect the phone:** Close or disconnect the **SuperBand** app on your phone — while connected to a phone, the badge stops BLE advertising and will not appear on your computer.
3. **Free `RESFS` space (when flashing from stock):** Delete existing photos/videos on the badge so there is maximum free space for the 68 KiB RCSP OTA loader.
4. **Enter Update mode (when updating an existing Tony E-Badge build):**
   - Swipe down from the top (Status Shade) → tap **Update**, **or**
   - Tap the screen → **Settings** → **Update (OTA)**, **or**
   - Send `ota` via `tools/tony_ble_debug.py`.

---

## 3. Flashing Over Bluetooth (BLE OTA)

### 3.1 Install `qix` (one-time setup)
Requires Python 3.10+:
```bash
git clone https://github.com/DonutCatDev/jieli-ble-badge-research.git
python3 -m pip install -e jieli-ble-badge-research/tools/qix-ble
```

### 3.2 Find the badge's BLE address
First try:
```bash
qix scan
```

**If `qix scan` prints `(no devices)` while the badge is on the Update screen** (common on macOS when the badge advertises as `EC-BADGE` with service `0000fd00-...`), run a quick `bleak` scan to get its CoreBluetooth UUID / MAC address:
```bash
python3 -c "
import asyncio
from bleak import BleakScanner
async def main():
    devs = await BleakScanner.discover(timeout=6.0, return_adv=True)
    for addr, (dev, adv) in sorted(devs.items(), key=lambda x: -(x[1][1].rssi or -999)):
        name = dev.name or adv.local_name or ''
        if any(k in name.upper() for k in ('EC-BADGE', 'BG02', 'LJ733', 'BADGE')):
            print(f'{addr}  rssi={adv.rssi}  name={name!r}  uuids={adv.service_uuids}')
asyncio.run(main())
"
```

### 3.3 Flash the `.ufw` image
Pass the discovered address (MAC on Linux/Windows, CoreBluetooth UUID on macOS) to `qix rcsp-flash`:
```bash
qix rcsp-flash <ADDRESS> firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw
```

### 3.4 What normal flashing output looks like
BG02 uses a **2-pass single-bank RCSP OTA** flow (~1–2 minutes total):
1. **Pass 1 (Loader staging):**
   - `[pass 1] auth OK` → uploads the 68 KiB `ble_app_ota.bin` loader into `RESFS`.
   - Ends with `[pass 1] result: E6=0x80 (loader downloaded, reconnect to transfer the application)`.
   - `qix` waits ~10 seconds for the badge to reboot into the loader (on macOS it may advertise under a new UUID; `qix` finds and reconnects automatically).
2. **Pass 2 (Application flash):**
   - `[pass 2] auth OK` → writes `app.bin` to `PRCT`.
   - Ends with `[pass 2] result: E6=0x00` and `OTA SUCCESS ✓ — the device will reboot into the new firmware`.

### 3.5 What happens if power or BLE drops?
- **Dropped during Pass 1:** `PRCT` has not been touched; the badge boots back into its previous firmware.
- **Dropped during Pass 2:** The badge remains in the RCSP OTA loader; re-run `qix rcsp-flash` to complete the flash.
- **Power loss during normal photo/video saves or deletes:** The media directory uses **A/B atomic sectors (`0x1A4000` / `0x1A5000`) with sequence numbers and CRC32** — the active slot is never overwritten in place, so the badge automatically rolls back to the previous valid index on boot.

---

## 4. Post-Flash Verification Checklist

After the badge reboots into the new firmware:

1. **Check BLE & Debug Console:**
   ```bash
   python3 tools/tony_ble_debug.py --cmd stat
   ```
   Confirm it reports the expected version (`TONY v1.11.1`), battery voltage/percentage, LVGL heap, and free media space.
   > **macOS note:** If macOS previously connected to the same peripheral in `EC-BADGE` mode, CoreBluetooth may briefly cache the old GATT table and hide `7E400005`. Toggling Bluetooth off/on in macOS refreshes the cache.
2. **Check Storage Initialization:**
   - Open **Radial Menu → Delete** (trash icon).
   - If the badge previously had factory SuperBand data in `0x1A4000..0x1A5FFF`, it will prompt **Storage needs format — Reset media index?** Tap **Format** (or, with Settings open on the badge, send `clear` over the BLE Debug Console) to initialize the A/B atomic directory cleanly.
3. **Check Core UI & Hardware Flows:**
   - **Gallery & Navigation:** Swipe between built-in wallpapers, tap to open the Radial Menu, swipe down from the top for the Status Shade.
   - **SuperBand Transfer:** Connect from the SuperBand phone app, upload a 240×240 photo and a short video/GIF, then delete one to confirm storage reclamation.
   - **Settings:** Test brightness steps and alert volume (`-` / `+`) tone preview.
   - **Power Management:** Wait 4s / 10s / 20s on a still photo to verify dimming and auto-sleep, then wake with the hardware button.
   - **Future OTA Path:** Open **Update (OTA)** and verify the badge advertises again for `qix` before exiting.
