# Tony E-Badge

An open-source firmware experiment for the RAYLAMON BG02 round Bluetooth badge.

The useful part of this project is not the list of games. It is the work needed to make a different interface speak the badge's FitPro/SuperBand media protocol while keeping a small, failure-tolerant media store.

**[Try the browser simulator](https://tony-emad.github.io/Tony-E-Badge/) · [Read the protocol notes](docs/PROTOCOL.md) · [Read the flashing warning](DISCLAIMER.md)**

## Start without hardware

Open the [live simulator](https://tony-emad.github.io/Tony-E-Badge/) and try the round UI, media gallery and simulated FitPro transfer flow. It runs in a browser and can also be downloaded as [`docs/index.html`](docs/index.html) for offline use.

The simulator is a protocol/UI reference. It is not proof that an unknown BG02 revision can run the firmware.

## Interface preview

These are screenshots from the Tony E-Badge interface and browser reference build:

| Gallery | Radial menu | Control Center | Settings |
| --- | --- | --- | --- |
| ![Gallery](docs/images/ui-gallery.png) | ![Radial menu](docs/images/ui-radial-menu.png) | ![Control Center](docs/images/ui-status-shade.png) | ![Settings](docs/images/ui-settings.png) |

| Games menu | Brick Breaker | Ice Climber | Core Shield |
| --- | --- | --- | --- |
| ![Games menu](docs/images/ui-games-menu.png) | ![Brick Breaker](docs/images/ui-game-bricks.png) | ![Ice Climber](docs/images/ui-game-ice.png) | ![Core Shield](docs/images/ui-game-shield.png) |

## What is in this repository

- A portable C FitPro receiver with a browser/WASM build.
- Protocol notes for discovery, clock/storage queries, Find equipment and media transfer.
- A 240×240 round UI with gallery, settings and small touch games.
- An A/B directory for media metadata, with sequence numbers and CRC32 validation.
- A Python BLE debug console for compatible Tony E-Badge firmware.
- A pre-flash checklist and a Docker-based source-build path using a user-supplied JieLi SDK.

The repository is intentionally specific about what is and is not verified. If you only want to inspect the protocol or UI, you do not need to flash anything.

## Hardware warning

> **Do not flash this because the Bluetooth name looks similar.** Custom firmware can erase data or brick the badge. The supported profile is the verified `LJ733_MB_V1.5` board with 2 MiB flash, chip key `0xB165`, and factory firmware `V35922`. Wireless rollback to stock is not available without a wired recovery backup.

Read [`DISCLAIMER.md`](DISCLAIMER.md) and [`docs/FLASHING.md`](docs/FLASHING.md) completely before installing a firmware image.

## Supported target

| Part | Verified value |
| --- | --- |
| Badge | RAYLAMON BG02, `LJ733_MB_V1.5` |
| SoC | JieLi AC7076A6 / AC707N / BR35 (`pi32v2`) |
| Flash | 2 MiB SPI NOR, `0x856015`, chip key `0xB165` |
| Display | 240×240 round ST7789P3 |
| Touch | CST816D over I²C0 |
| Factory firmware | `V35922` |

The 4 MiB E87/DG01 variants and unverified BG02 revisions are not supported.

## The interesting technical pieces

### FitPro media transfer

The receiver handles the UART GATT service (`7E400001/2/3/4`) and the media framing used by the tested SuperBand flow. The protocol notes describe the frame layout, sequence acknowledgements and retry behavior. The host-side harness in [`tests/test_fitpro.c`](tests/test_fitpro.c) uses fake NOR flash so failure cases can be inspected without risking a badge.

The reasoning behind those cases is documented in [`docs/FAILURE-INJECTION.md`](docs/FAILURE-INJECTION.md).

### Small NOR media store

The media region is only about 208 KiB. Metadata is committed to alternating 4 KiB directory sectors. On startup, the receiver validates both copies and selects the newest valid sequence; if the newest copy is damaged, it can fall back to the previous one. An interrupted write is not treated as a successful commit.

### UI and firmware

The firmware sources, JieLi SDK patch and prebuilt images are under [`firmware/`](firmware/). The browser implementation lives under [`simulator/`](simulator/); the published page is [`docs/index.html`](docs/index.html).

## Firmware download

- [BG02 v1.11.1 `.ufw`](firmware/bg02/tony-e-badge-bg02-v1.11.1.ufw)
- [Pre-flash verification and BLE OTA guide](docs/FLASHING.md)
- [Firmware build details and checksums](firmware/bg02/README.md)
- [Safety limitations](DISCLAIMER.md)

The vendor SDK and factory firmware dumps are not included. Confirm the exact board profile and make a verified wired backup before attempting an install.

## How to contribute

Useful contributions do not require owning a badge:

1. Try the [browser simulator](https://tony-emad.github.io/Tony-E-Badge/).
2. Check the protocol notes against another FitPro/JieLi device.
3. Open an issue with the exact board revision, factory firmware, phone OS and reproduction steps.
4. Improve the host-side failure cases or the simulator, and include a short explanation of the behavior you changed.

Please do not submit a firmware report without the board revision. A similar Bluetooth name is not enough to identify compatible hardware.

## Current limits

Camera capture, QR transfer, badge-to-badge transfer and a universal stock-recovery path are incomplete. The simulator accepts controlled local inputs and should not be read as a guarantee of physical behavior.

## License

[MIT](LICENSE). This is an independent community project, not an official RAYLAMON, JieLi or SuperBand product.
