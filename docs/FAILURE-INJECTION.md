# Failure-injection notes

The media receiver writes into a small NOR region on a wearable. Testing only the happy path is not enough: a BLE write can be corrupted, an erase can be interrupted, or power can disappear while the metadata directory is being replaced.

This repository keeps a host-side harness in [`tests/test_fitpro.c`](../tests/test_fitpro.c). It includes the receiver and media-store code with a fake 2 MiB NOR device, so the failure cases can be inspected without flashing a badge.

This is a host-side model, not a hardware qualification report. It does not prove that an unknown BG02 revision is compatible or that a physical power cut has identical timing.

## What the fake flash models

The harness deliberately models the constraints that matter to the storage code:

- A write can only clear NOR bits; it cannot turn a `0` back into a `1`.
- Erase is separate from write and can be interrupted through the `during_erase` hook.
- `power_cut` makes a write fail before data lands.
- Reboot clears the in-memory directory and reloads the two on-flash copies.
- BLE media data is delivered in fragments, including a deliberately corrupted chunk.

The implementation is intentionally small. It uses a byte array for flash and provides the minimal platform functions required by `tony_fitpro.h`.

## Cases covered by the harness

| Failure or boundary | Expected behavior | Where to inspect |
| --- | --- | --- |
| One media chunk has a bad checksum | Request the same sequence again instead of aborting the upload | `chunk(..., corrupt)` and the `1001` assertion |
| Reboot after a successful upload | Rebuild the directory and preserve the media bytes | `upload(9000, 1)` followed by `reboot()` |
| Power loss during a directory save | Keep the previous valid directory | `power_cut = 1` around `tony_media_delete()` |
| Newest directory copy has a flipped bit | Fall back to the older valid copy | The `media_slot` byte flip before `reboot()` |
| Both directory copies are invalid | Refuse new uploads until an explicit format/reset | `tony_media_reset()` case |
| Storage is full by size | Reject the next upload without overwriting existing media | Three 60,000-byte uploads and a fourth attempt |
| A deleted media slot becomes a hole | Reuse the hole without moving unrelated media | `tony_media_delete(1, 0)` case |
| Storage is full by item count | Reject another item even when space remains | `TONY_MAX_ITEMS` loop |
| Erase takes too long | Abort the receive cleanly and keep the receiver state consistent | `during_erase = abort_mid_erase` |
| Two protocol frames arrive in one BLE write | Parse and handle both frames | The final combined-frame case |
| Destructive debug commands arrive outside Settings | Deny `clear`, `ota`, `reboot` and page changes | `DENIED` assertions near the end of the harness |

## Why the directory is A/B

The media metadata lives in two alternating 4 KiB sectors. A commit writes the next sequence to the inactive sector, reads it back, and only then makes it the active copy in memory. On startup, the receiver validates both sectors and selects the newest valid sequence. If one copy is damaged, the other copy remains usable.

The A/B scheme protects the index, not an in-progress media upload. A partial media object is still rejected unless its final length and checksum are accepted, and the recovery behavior must be checked separately on the target hardware.

## How to extend the review

Useful additions would model one failure at a time and state the expected result before implementing it. Examples:

- reset at each boundary between the length prefix and the first media bytes
- fail a write after only part of a buffer has landed
- corrupt the stored media checksum after a valid directory commit
- exercise sequence-number wraparound
- compare a real badge power interruption with the fake flash timing

Please include the board revision and factory firmware when reporting physical results. A matching Bluetooth name is not enough to identify the flash layout.
