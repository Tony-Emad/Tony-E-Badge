# Tony E-Badge — notes for Claude

See `AGENTS.md` for full hardware specifications, flash layout, safety rules, and repository structure.

- Target hardware: **RAYLAMON BG02** (`LJ733_MB_V1.5`, JieLi `AC7076A6` / `AC707N` / `BR35`, 2 MiB flash `0x856015`, chip key `0xB165`, `ST7789P3` 240×240 round LCD, `CST816D` touch). Never cross-flash 4 MiB E87/DG01 builds.
- Keep stack usage minimal in `firmware/bg02/tony_ui.h` and `tony_fitpro.h` (see `docs/BG02-STACK.md`).
- Keep `simulator/Tony-E-Badge.html` and `docs/index.html` in sync when updating the browser simulator.
- Never commit proprietary JieLi SDK files, factory dumps, or private keys.
