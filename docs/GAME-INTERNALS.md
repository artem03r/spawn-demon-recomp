# Spawn: In the Demon's Hand -- Game Internals

Facts about **Spawn: In the Demon's Hand** (Capcom, USA, `T1216N`, V1.000), measured from the owner's disc and recorded for clean-room configuration.

## Disc & Executable Identity

| Property | Value | How Measured |
|---|---|---|
| Title | `SPAWN IN THE DEMONS HAND` | `IP.BIN` header (`dcdisc info`) |
| Region | `USA` | `IP.BIN` header |
| Product Code | `T1216N` | `IP.BIN` header |
| Disc Version | `V1.000` (`20000830`) | `IP.BIN` header |
| Boot Executable | `1ST_READ.BIN` | `dcdisc` / `dreamcomp/tools/dc.py setup` |
| `1ST_READ.BIN` Size | `1,220,228` bytes (`0x129E84`) | File length of extracted `1ST_READ.BIN` |
| `1ST_READ.BIN` SHA-1 | `17b6e0022558b8132c94fad22f53ad0dae7cc26d` | `sha1` of plain `1ST_READ.BIN` |
| `1ST_READ.BIN` SHA-256 | `8f085c28f6a579662f95b65b0611f1dc08dded35fd5c6e676821c72a5384ed5f` | `sha256` of plain `1ST_READ.BIN` |

## Memory Map & Entry Point (`1ST_READ.BIN`)

| Property | Address / Range | Notes |
|---|---|---|
| Load Address | `0x8C010000` | P1-cached SH-4 RAM base for `1ST_READ.BIN` |
| Link Address | `0x0C010000` | Virtual/physical link base |
| Entry Point | `0x8C010000` | Sets `CCR` (`0xFF00001C`) and jumps to CRT0 (`0x0C0CFD20`), then `main` (`0x0C010080`) |
| Primary `.text` + Pools | `0x8C010000 .. ~0x8C07DA28` | Core game loop, projection wrappers, overlay loader |
| `.rodata` / `.data` | `0x8C07DA28 .. ~0x8C0CE000` | Filename/dispatch tables, SDK banners, static tables |
| Middleware `.text` | `0x8C0CE000 .. ~0x8C130B40` | CRT0, Shinobi 1.62, Kamui 1.11, CRI ADX/SFD, modem/socket libs |
| Trailing `.data` | `0x8C130B40 .. 0x8C139E84` | Initialized data and trailing zero-padded structures |
| App & Middleware `.bss` | `0x0C13DF00 .. 0x0C3E5800` | Cleared by CRT0 (`0x0C13DF00..0x0C374C80` app, `0x0C374C80..0x0C3E5800` SDK) |
| Overlay / Heap Arena | `0x0C458000 .. 0x0CE60000` | `0x00A08000` bytes cleared at `0x8C01159E`; hosts dynamic SH-4 overlays |
| System Work Area | `0x0CFE0000 .. 0x0CFFC000` | `0x0001C000` bytes cleared at `0x8C011594`; Ninja context at `0x0CFE3000` |

## Dynamic SH-4 Overlays

| Binary | Size (Bytes) | Guest RAM Base | Role |
|---|---|---|---|
| `MOVIE.BIN` | `3,505` | `0x8C458000` | Sofdec FMV playback (`CAPCOM.SFD`) |
| `GGAM.BIN` | `662,992` | `0x8C558000` | Main 3D gameplay engine (Battle Royal / Team Battle / Boss Attack) |
| `GEND.BIN` | `63,788` | `0x8C558000` | Ending, credits, and game-over flow (shares `0x8C558000` slot) |
| `EFFMAIN.BIN` | `440,220` | `0x8C8E0000` | Visual effects / particle engine |
| `SST_BASE.BIN` | `28,004` | `0x8C9A0000` | Shared stage collision / geometry helper |
| `SST*.BIN` (24 files) | `1,232 .. 21,856` | `0x8C9C8000` | Stage, challenge, and map script overlays |
| `ASKLIBS.BIX` | `637,876` | `0x8CA00000` | ACCESS Co. `ntAsk` / `ntDic` network/lobby overlay |
| `SPL*.BIN` (39) + `MP*.BIN` (49) | `408 .. 31,480` | Heap-relocated (`.RMP`) | Character & special-move SH-4 modules paired with `.RMP` relocation maps |

Note: `AICADRV.BIN` (`59,264` B) is the AICA ARM7 audio driver. `COMMON.BIN`, `DAMAGE.BIN`, `NR.BIN`, `P_SELECT.BIN`, and `PL*_*.BIN` (`17` files) are `DTPK` audio banks. `GAME.BIN` (`251,684,208` B) is an MPEG-PS/Sofdec media stream (`0x000001BA`), not code.

### `GGAM.BIN` (`0x8C558000`) Overlay Interface & Input Structs

- **Entry & Dispatch Table**: `+0x0000` (`0x0C5806E0`) is the primary initialization/entry function; `+0x0004` (`0x0C558074`) points to metadata/sub-tables; `+0x0008` (`0x0C558084`) points to a `71`-entry function dispatch table (`0x0C558084..0x0C55819C`, covering `0x0C596060`, `0x0C58DD00`, `0x0C5D0660`, `0x0C598900`, `0x0C5E81C0`, etc.).
- **Maple Input Bridge (`1ST_READ.BIN` -> `GGAM.BIN`)**: `1ST_READ.BIN` polls `pdGetPeripheral` (`0x0C0D4290`) across 4 ports at `0x8C023FAA..0x8C024044`, writing into the `0x0CFE0300` work block. `GGAM.BIN` reads `0x0CFE0300` (`161` refs) and `0x0CFE0320` (`105` refs) directly rather than calling `1ST_READ.BIN` by fixed address, and touches `0x0CFE3000` (Ninja projection/camera context) at `0x8C5E4794` (`0x8C5E4700..0x8C5E4798`) and `0x8C5E8C2C`.

## Verified Widescreen Projection Constants (`1ST_READ.BIN`)

| Symbol / Data | File Offset (`1ST_READ.BIN`) | Guest RAM Address | Stock Value / Notes |
|---|---|---|---|
| Horizontal Scale #1 (`1/640`) | `0x007C58` | `0x8C017C58` | `0x3ACCCCCD` (`0.0015625f`); `16:9` value `0x3A99999A` (`0.001171875f`). Feeds `njSetAspect` (`0x0C053C00`) via `0x0CFE3058`. |
| Horizontal Scale #2 (`1/640`) | `0x007F20` | `0x8C017F20` | `0x3ACCCCCD` (`0.0015625f`); `16:9` value `0x3A99999A` (`0.001171875f`). Twin projection wrapper feeding `njSetAspect` (`0x0C053C00`). |
| Vertical Scale (`1/480`) | `0x007C5C` / `0x007F28` | `0x8C017C5C` / `0x8C017F28` | `0x3B088889` (`0.0020833334f`); leave unchanged for Hor+ widescreen. |
| Normalization Epsilon (Do Not Patch) | `0x00A97C` | `0x8C01A97C` | `0x3ACCCCCD` (`0.0015625f`); `fcmp/gt` guard after `fsrra` in `0x8C01A8D0..0x8C01A94E`, unrelated to aspect scaling. |

See [docs/findings/phase-00.md](findings/phase-00.md) for the full Phase 00 survey, SDK banners, and Phase 04 input/camera notes.
