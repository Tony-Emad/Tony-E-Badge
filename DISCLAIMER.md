# Disclaimer

This project is provided for personal, educational, and hardware research use on devices you own.

- **Risk of bricking / data loss:** Flashing custom firmware over BLE (`AE00` RCSP) modifies the badge's application partition and uses part of the resource area for OTA loader staging. There is currently **no wireless rollback** to stock `V35922` firmware without an internal wired backup (e.g. Raspberry Pi Pico W connected to the internal USB pads).
- **Verify hardware first:** Only target verified `BG02` (`LJ733_MB_V1.5`, 2 MiB flash, chip key `0xB165`) hardware. A BLE name alone does not guarantee identical flash partitioning.
- **No vendor binaries:** This repository does not distribute proprietary vendor SDKs, factory flash dumps, or private signing keys.
- Use entirely at your own risk.
