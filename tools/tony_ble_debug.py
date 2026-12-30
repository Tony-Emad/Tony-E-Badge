#!/usr/bin/env python3
"""
Tony E-Badge — Wireless BLE Debug Console (macOS / Linux / Windows)
Connects to Tony E-Badge (LJ733_V1_BadgeOK) over BLE characteristic 7E400005
to read live status, stream real-time debug logs, and send remote commands.

Usage:
  python3 tools/tony_ble_debug.py              # scan, connect, and stream logs
  python3 tools/tony_ble_debug.py --cmd stat   # run a single command and print reply
  python3 tools/tony_ble_debug.py --cmd ota    # switch badge into BG02 UPDATE (AE00) mode
"""
import argparse
import asyncio
import sys
from bleak import BleakClient, BleakScanner

DBG_CHAR_UUID = "7e400005-b5a3-f393-e0a9-e50e24dcca9d"
TARGET_NAMES  = ("LJ733_V1_BadgeOK", "BG02", "EC-BADGE", "Tony E-Badge")


async def find_badge(addr_hint: str | None, timeout: float = 8.0):
    if addr_hint:
        dev = await BleakScanner.find_device_by_address(addr_hint, timeout=timeout)
        if dev:
            return dev
    print(f"Scanning for Tony E-Badge ({', '.join(TARGET_NAMES)})...")
    devices = await BleakScanner.discover(timeout=timeout)
    for d in devices:
        name = d.name or ""
        if any(t.lower() in name.lower() for t in TARGET_NAMES):
            print(f"Found: {name} [{d.address}]")
            return d
    return None


async def run_console(addr_hint: str | None, one_cmd: str | None):
    dev = await find_badge(addr_hint)
    if not dev:
        print("ERROR: Tony E-Badge not found. Make sure it is powered on and not connected to SuperBand.")
        sys.exit(1)

    def on_notify(_sender, data: bytearray):
        txt = data.decode("utf-8", errors="replace").rstrip("\r\n")
        print(f"[BADGE] {txt}", flush=True)

    async with BleakClient(dev) as client:
        print(f"Connected to {dev.name} [{dev.address}]")
        try:
            snap = await client.read_gatt_char(DBG_CHAR_UUID)
            print(f"[STAT]  {snap.decode('utf-8', errors='replace')}")
        except Exception as e:
            print(f"ERROR: Debug characteristic {DBG_CHAR_UUID} not found ({e}).")
            print("Note: If the badge is still on factory V35922, flash Tony E-Badge first.")
            sys.exit(1)

        await client.start_notify(DBG_CHAR_UUID, on_notify)

        if one_cmd:
            await client.write_gatt_char(DBG_CHAR_UUID, one_cmd.encode("utf-8"), response=False)
            await asyncio.sleep(1.5)
            return

        print("Interactive BLE Debug Console ready.")
        print("Commands: stat | log | ota | page <0-11> | clear | reboot | quit")
        print("ota, clear and reboot need Settings open on the badge (v1.11.4+); page 9 (Settings) is refused.")
        loop = asyncio.get_running_loop()
        while True:
            line = await loop.run_in_executor(None, sys.stdin.readline)
            if not line:
                break
            cmd = line.strip()
            if not cmd:
                continue
            if cmd in ("quit", "exit", "q"):
                break
            await client.write_gatt_char(DBG_CHAR_UUID, cmd.encode("utf-8"), response=False)


def main():
    p = argparse.ArgumentParser(description="Tony E-Badge BLE Debug Console")
    p.add_argument("--addr", help="Optional BLE address / macOS UUID")
    p.add_argument("--cmd", help="Run a single command (stat, log, ota, reboot, clear, page N)")
    args = p.parse_args()
    try:
        asyncio.run(run_console(args.addr, args.cmd))
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
