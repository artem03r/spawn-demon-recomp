# Phase 0: Disc Survey & Binary Inspection (`Spawn: In the Demon's Hand`, USA)

Clean-room survey conducted against the owner's disc image using `dreamcomp`'s `dcdisc` tooling and direct binary inspection. No disc bytes or copyrighted assets are stored in this repository.

## Disc Metadata (`dcdisc info`)

| Field | Value |
|---|---|
| Title | `SPAWN IN THE DEMONS HAND` |
| Product Number | `T1216N` |
| Version / Date | `V1.000` (`20000830`) |
| Company | `SEGA LC-T-12` (Capcom) |
| Region | `USA` |
| Boot Executable | `1ST_READ.BIN` (`1,220,228` bytes / `0x129E84`) |
| `1ST_READ.BIN` SHA-1 | `17b6e0022558b8132c94fad22f53ad0dae7cc26d` |
| `1ST_READ.BIN` SHA-256 | `8f085c28f6a579662f95b65b0611f1dc08dded35fd5c6e676821c72a5384ed5f` |
| Windows CE | `no` (Katana / Shinobi SDK) |
| Peripherals (`IP.BIN`) | `0x0019A10` (VGA box, Puru Puru pack, Memory card / VMU, Start, A, B, D-pad, X button, Y button) |
| Disc Tracks | 3 tracks (`1`: data LBA 0, 300 sectors; `2`: audio LBA 450, 526 sectors; `3`: data LBA 45000, 504,150 sectors) |
| Filesystem Inventory | 779 files (`140` `.BIN`, `88` `.RMP`, `4` `.BIX`, `33` `.ADX`, `18` `.SFD`, `290` `.TEX`, `114` `.MDL`, `35` `.MOB`, `35` `.SDF`, `18` `.SMD`, `1` `.FON`, `2` `.INI`, `1` `.PVR`) |

## Memory Map & `1ST_READ.BIN` Layout

- **Katana Load / Link Layout**: `load_address = 0x8C010000`, `link_address = 0x0C010000`, `entry = 0x8C010000` (plain / unscrambled GD-ROM binary).
- **Entry & CRT0**: `0x8C010000` configures `CCR` (`0xFF00001C`) and jumps to CRT0 at `0x0C0CFD20`, which clears BSS via the linker section table (`0x8C07DA10..0x8C07DA44` and `0x8C12AD78..0x8C12ADB4`) and calls `main` at `0x0C010080`.
- **Approximate Section Boundaries (`1ST_READ.BIN`)**:
  - `0x8C010000 .. ~0x8C07DA28` (file `0x000000 .. 0x06DA28`): Primary game `.text` + inline literal pools (~449 KB).
  - `0x8C07DA28 .. ~0x8C0CE000` (file `0x06DA28 .. 0x0BE000`): `.rodata` / `.data` (asset/overlay dispatch tables, UI/system strings, SDK metadata, ~329 KB).
  - `0x8C0CE000 .. ~0x8C130B40` (file `0x0BE000 .. 0x120B40`): Secondary `.text` + middleware `.rodata` (CRT0, Shinobi 1.62, Kamui 1.11, CRI ADX/SFD, network/modem stack, ~404 KB).
  - `0x8C130B40 .. 0x8C139E84` (file `0x120B40 .. 0x129E84`): Initialized `.data` + zero-padded trailing data (~37.7 KB).
  - `0x0C13DF00 .. 0x0C374C80`: Application `.bss` (~2.27 MB, cleared by CRT0).
  - `0x0C374C80 .. 0x0C3E5800`: Middleware `.bss` (~451 KB, cleared by CRT0).
  - `0x0C458000 .. 0x0CE60000`: Dynamic overlay / heap arena (`0x00A08000` = `10,518,528` bytes, zeroed at `0x8C01159E`).
  - `0x0CFE0000 .. 0x0CFFC000`: Fixed system work area (`0x0001C000` = `114,688` bytes, zeroed at `0x8C011594`; holds Ninja/projection work struct at `0x0CFE3000` and display/system state).

## Overlay & Binary Classification (`dcdisc scan` + Header Inspection)

Unlike single-binary Katana titles, *Spawn: In the Demon's Hand* uses **both fixed-base and `.RMP`-relocated SH-4 code overlays** loaded dynamically into `0x0C458000..0x0CE60000`.

### 1. Fixed-Address SH-4 Overlays

| File | Size (Bytes) | SHA-1 | Base Address | Purpose & Verification |
|---|---|---|---|---|
| `MOVIE.BIN` | `3,505` | `e02010fef7ef91fd9342d9932ed19c48ce4ecc70` | `0x8C458000` | Sofdec FMV playback overlay (`CAPCOM.SFD`); `14` RTS, `13` prologues, `1.00` literal-pool pointer ratio. Entry `0x0C4580C0`. |
| `GGAM.BIN` | `662,992` | `1460ec5aa8cb79d506fff9bf7439531bd68436c1` | `0x8C558000` | Main 3D gameplay overlay (Battle Royal, Team Battle, Boss Attack, 4P HUD); `1,313` RTS, `1,290` prologues, `0.89` pointer ratio. Entries `0x0C5806E0`, `0x0C558074`, `0x0C558084`. |
| `GEND.BIN` | `63,788` | `fc5dafcf3cbb5475d1488d71723cd59d72b6954a` | `0x8C558000` | Ending / credits / game-over overlay (shares slot with `GGAM.BIN`); `116` RTS, `105` prologues, `0.96` pointer ratio. Entries `0x0C55BFA6`, `0x0C55BF80`. |
| `EFFMAIN.BIN` | `440,220` | `d23934bf1e45cd53d56ba3c75c8b9ce202efe3e2` | `0x8C8E0000` | Particle / visual effects engine overlay; `613` RTS, `962` prologues, `0.85` pointer ratio. Entries `0x0C905DE0`, `0x0C8E01C4`, `0x0C8E00A8`, `0x0C9077E0`. |
| `SST_BASE.BIN` | `28,004` | `b482da768da7aaf275275893a24c778b50ec653f` | `0x8C9A0000` | Shared stage/collision base overlay; `113` RTS, `112` prologues, `0.95` pointer ratio. |
| `SST*.BIN` (24 files) | `1,232..21,856` | (per-stage) | `0x8C9C8000` | `SST00.BIN`, `SSTCH01..05.BIN`, `SSTMA01..12.BIN`, `SSTEX01..06.BIN`: stage/challenge logic overlays (`0.80..0.98` pointer ratio, verified SH-4 prologues). |
| `ASKLIBS.BIX` | `637,876` | `4babf2090e6af1b0611dd088184870794b8077dc` | `0x8CA00000` | ACCESS Co. `ntAsk` / `ntDic` network/lobby library overlay (`574` RTS, `344` prologues, SH-4 dispatch table `0x0CA004C6..0x0CA0086A`). |
| `MAIGO.BIN` / `SG_DPLDR.BIN` | `14,856` each | `15d38cee...` / `ade88f68...` | Self-relocating | Sega DreamPassport launcher stubs (`2_DP.BIN` handoff, `42..49` RTS). |

### 2. Relocatable `.BIN` + `.RMP` SH-4 Overlays

- **`SPL00.BIN..SPL37.BIN` (`39` files, `4,268..21,648` B)** and **`MP*.BIN` (`49` files, `408..31,480` B, e.g., `MPSPA.BIN`)**: Paired 1:1 with `.RMP` relocation maps (lists of 32-bit offsets patched at load time). Verified SH-4 function prologues (`2FE6 7FFC ...` at `MPSPA.BIN+0x2AA0` and `D210 E048 2FE6 4F22 ...` at `SPL00.BIN+0x25E0`) for character/special-move logic.

### 3. Non-SH-4 Data & Audio Files

- **`AICADRV.BIN`** (`59,264` B, SHA-1 `ffd0aaca18e36a9592e2a6772e2eaa136b860011`): AICA ARM7 sound driver (ARM7 branch table `ea000142...`).
- **DTPK Sound Banks (`17` `.BIN` files)**: `COMMON.BIN` (`823,684` B), `DAMAGE.BIN` (`360,272` B), `NR.BIN` (`402,300` B), `P_SELECT.BIN` (`416,424` B), and `PL01_SPACHR.BIN..PL23_ADMCHR.BIN` (`13` character banks) — all begin with `DTPK` (`0x4B505444`) audio pack headers, zero SH-4 code.
- **`GAME.BIN`** (`251,684,208` B): MPEG-PS / CRI Sofdec stream (`0x000001BA` pack header), not SH-4 code.
- **`MEMDEF.BIN`** (`3,382,544` B) & **`DM37_CONNECT.BIX` / `DM38_CONNECT.BIX` / `DM40_CONNECT.BIX`**: Offset-table asset/UI packs (non-code; short substrings flagged by heuristic scan are data collisions).

> [!IMPORTANT]
> Because `GGAM.BIN`, `EFFMAIN.BIN`, `MOVIE.BIN`, `SST_BASE.BIN`, `SST*.BIN`, `SPL*.BIN`, and `MP*.BIN` contain SH-4 code loaded at runtime, Phase 01 (`1ST_READ.BIN` menus/title) can execute statically from `1ST_READ.BIN`, while Phase 03 full gameplay will require translating or interpreting these dynamic overlays (using `dreamcomp` `overlay = true` / runtime overlay dispatch).

## SDK & Middleware Banners (`1ST_READ.BIN` & `ASKLIBS.BIX`)

- **Shinobi**: `Shinobi Library for Dreamcast Version 1.62` (`0x8C12AED8`), `Shinobi Ver 1.62 Build:Aug 30 1999 17:32:03` (`0x8C12AF55`)
- **Kamui / Ninja**: `KAMUI Ver 1.11.0.0 Build:Jul 26 1999 19:23:10` (`0x8C12D20D`), `NLOBJPUT Ver 0.99` (`0x8C08D940`), `NLSPRITE Ver 0.2` (`0x8C08D98C`)
- **System / Peripheral SDK**: `syStart Ver 1.15`, `gdFs Ver 1.08`, `pd Ver 1.50`, `pdKbd Ver 1.51`, `pdVib Ver 1.02`, `pdLcd Ver 1.04`, `bu Ver 1.47`, `syMalloc Ver 1.50`, `syCbl Ver 1.10`, `ov Ver.1.00`
- **CRI Middleware**: `ADXF Ver.5.53 Build:Jun 07 1999`, `ADXT Ver.5.66 Build:Aug 26 1999`, `CRI SFD Ver.1.14 Build:Jun 02 1999`, `mwPly Ver.1.30`, `mwSfd Ver.1.30`, `CRI DCT Ver.1.17`
- **Networking / Lobby**: `mdmAPI Ver. 3.04`, `modem Ver 1.0306`, `ntInf Ver 2.00`, `ntTcp Ver 1.00`, `ntPpp Ver 1.00`, `ntSoc Ver 1.02`, `SOCKET LIB Version 1.03`, `direct5.capcom.co.jp` (`0x8C088470`), and in `ASKLIBS.BIX`: `ntAsk Ver 1.05`, `ntDic Ver 1.05` (`ACCESS CO.,LTD.`).

## Verified Widescreen Projection Addresses (Phase 04 Groundwork)

Public Flycast cheat lists cite `02017C58 3A99999A` alongside a truncated second address `0217F20`. Direct disassembly of `1ST_READ.BIN` resolves both addresses cleanly:

1. **Primary `1/640` Horizontal Aspect Scale #1**:
   - File offset in `1ST_READ.BIN`: `0x007C58` -> Guest RAM: **`0x8C017C58`**
   - Stock 4:3 float: `0x3ACCCCCD` = `0.0015625f` (`1.0f / 640.0f`).
   - Used by projection setup function `0x8C01799C..0x8C017C00` (at `0x8C017B50 mova -> 0x8C017C58`): computes `ax = width * (1/640)` into `0x0CFE3058` and `ay = height * (1/480)` (using `0x3B088889` at `0x8C017C5C`) into `0x0CFE305C`, then invokes Ninja `njSetAspect(ax, ay)` at `0x0C053C00`.
2. **Primary `1/640` Horizontal Aspect Scale #2**:
   - File offset in `1ST_READ.BIN`: `0x007F20` -> Guest RAM: **`0x8C017F20`** (the truncated `0217F20` cheat is `02017F20 3A99999A`).
   - Stock 4:3 float: `0x3ACCCCCD` = `0.0015625f` (`1.0f / 640.0f`).
   - Used by twin projection setup function `0x8C017CC6..0x8C017EC4` (at `0x8C017DCA mova -> 0x8C017F20`): computes `ax = width * (1/640)` and `ay = height * (1/480)` (`0x3B088889` at `0x8C017F28`), stores into `0x0CFE3058` / `0x0CFE305C`, and invokes `njSetAspect` (`0x0C053C00`) followed by `0x0C054370`.
3. **16:9 Anamorphic Math & False-Positive Guard**:
   - Patching `1/640` to `(4/3) / aspect * (1/640)` yields `0.0015625f * (4/3) / (16/9) = 0.001171875f` (`0x3A99999A`) at 16:9, compressing horizontal Ninja projection scale by `0.75x` so 3D geometry renders unstretched when expanded to widescreen.
   - A 3rd `0x3ACCCCCD` occurrence at **`0x8C01A97C`** (`0x00A97C`) is **NOT** a projection aspect constant; disassembly (`0x8C01A93E mova -> 0x8C01A97C`, `fcmp/gt fr2, fr4`) shows it is a near-zero denominator guard after `fsrra` (`1/sqrt`) normalization. Do not patch `0x8C01A97C`.
   - `njSetAspect` (`0x0C053C00`) and `0x0C054370` do not appear inside `GGAM.BIN` or `EFFMAIN.BIN` (`0` hits); both overlays share the `0x0CFE3000` Ninja context managed by `1ST_READ.BIN`.

## Input & Camera Handling Notes (Phase 04 Planning)

- **Maple Peripherals**: `IP.BIN` (`0x0019A10`) declares Standard Controller (`Start`, `A`, `B`, `D-pad`, `X`, `Y`), `VMU`, `Puru Puru` vibration pack, and `VGA box` across up to `4` local player ports (`PLAYER 1..4` in `GGAM.BIN`). `1ST_READ.BIN` links `pd Ver 1.50`, `pdKbd Ver 1.51`, and `pdVib Ver 1.02` (standard Maple polling via `0x0C0D3680` / `0x0C0D39A2` during initialization).
- **Camera / Aim Architecture**: Because retail Dreamcast controllers lack a second analog stick, *Spawn: In the Demon's Hand* uses single-stick movement with trigger/button camera turning and target lock-on (`BOSS ATTACK`, `BATTLE ROYAL`, `TEAM BATTLE` modes in `GGAM.BIN`). Once `GGAM.BIN` is running in Phase 03, locating the player camera yaw/turn state inside `GGAM.BIN` (`0x8C558000..0x8C5F9DB0`) and `1ST_READ.BIN` Maple pad reads will enable optional Phase 04 twin-stick / mouselook camera control via `dreamcomp` `independent_aim`.
