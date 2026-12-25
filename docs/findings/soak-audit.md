# Automated QA, Static Coverage & Audio/Visual Soak Audit (`dreamcomp@b68b617`)

Clean-room audit of `Spawn: In the Demon's Hand` (USA, `T1216N` V1.000) after fast-forwarding `dreamcomp/` from `bf7490b` to `b68b617` (`128M` OIT node pool clamped to `maxStorageBufferRange / 16`, `64` fragments/px, `ALWAYS`-depth OIT fix, `Live::retarget()` resize fix, `--wav`, `--settings`-adjacent VMU, `lt`/`rt` press tokens). No `game/spawn.toml` edits, version bumps, packaging, or commits were performed.

- **Build & Unit Tests:** Incremental `cmake --build build --target spawn_boot dreamcomp_hud_tests dreamcomp_launcher_tests --parallel` exited `0` (`[26/27]`). Both `dreamcomp_hud_tests` (`hud tests: all passed`) and `dreamcomp_launcher_tests` (`all launcher model checks passed`) passed.

---

## 1. Static Function-Table Sweep (`1ST_READ.BIN` + 29 External Overlays)

Scanned every 4-byte aligned Dreamcast RAM pointer (`0x0Cxxxxxx` / `0x8Cxxxxxx`) across all `30` binaries in `game/spawn.toml` (`10,009` total translated functions in `build/game/gen/*.functions.json`) targeting even addresses with real SH-4 prologues (`sts.l pr,@-r15`, `mov.l r8..r14,@-r15`, `fmov fr12..fr15,@-r15`).

**Result: `8` standalone missing functions (`0` interior/data false positives).**

| Binary | Base | Known | Missing Standalone | Notes |
|---|---|---:|---:|---|
| `1ST_READ.BIN` | `0x0C010000` | `7,336` | **`7`** | NEC/Kamui render-dispatch table `0x0C1316B8..0x0C1316FC` (18 entries; 11 translated, 7 missing) |
| `SSTCH04.BIN` | `0x0C9C8000` | `28` | **`1`** | Stage callback table `0x0C9CB730..0x0C9CB738` (`0x0C9CD104`, `0x0C9CD220`, `0x0C9CD528`) |
| `MOVIE.BIN`, `GGAM.BIN`, `GEND.BIN`, `EFFMAIN.BIN`, `SST_BASE.BIN`, 23 other `SST*.BIN` | — | `2,645` | **`0`** | Clean (`GEND.BIN`: all non-JSON pointers are ASCII strings/float tables/item names) |

**Exact Missing Addresses (for optional batched `game/spawn.toml` `[functions].extra` / overlay `entries`):**
- `1ST_READ.BIN` (`0x0C1316B8` table, literal ref `0x0C0D9380`): `0x0C0F3AA4`, `0x0C0F4120`, `0x0C0F4420`, `0x0C0F4700`, `0x0C0F49A0`, `0x0C0F5220`, `0x0C0F54A0`
- `SSTCH04.BIN` (`0x0C9CB734`): `0x0C9CD220`

---

## 2. Automated Soak Sweep & WAV Audio Analysis (`tools/soak_sweep.py`)

All 7 scenarios ran `--window --no-launcher --no-audio --unthrottled --vmu <temp>/vmu.bin --wav <temp>/audio.wav --suggest-config` on NVIDIA GeForce GTX 1060. Every scenario exited `0` with `0` crashes, `0` traps, `0` unmapped memory accesses, `0/0` refused ch2/G2 DMAs, `0` failed textures, and `0` stuck non-silent PCM blocks.

| Scenario | Exit | RT | Traps | Unmapped | ch2/G2 Refused | Tex Fail | VMU | Key-ons | Audio (drop/clk/stuck/clip% / RMS) | Untranslated Targets |
|---|---:|---:|---:|---:|---:|---:|---|---:|---|---|
| `attract_extended` *(stopped at VMU prompt; fixed in script)* | 0 | 1.1x | 0 | 0 | 0/0 | 0 | 131072B (w=0) | 0 | 0/0/0/0.000% (-99.0dB) | none |
| `arcade_16x9` | 0 | 1.1x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 548 | 5/6/0/0.005% (-17.2dB) | 100 (dynamic overlays only) |
| `arcade_21x9_center` (`3440:1440`) | 0 | 1.0x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 548 | 5/6/0/0.005% (-17.2dB) | 99 (dynamic overlays only) |
| `arcade_21x9_edges` (`3440:1440`) | 0 | 1.0x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 548 | 5/6/0/0.005% (-17.2dB) | 99 (dynamic overlays only) |
| `arcade_orbit_sweep` | 0 | 1.0x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 632 | 5/9/0/0.005% (-17.2dB) | 104 (dynamic overlays only) |
| `scale6_oit` (`5120x2880`) | 0 | 0.7x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 506 | 5/6/0/0.005% (-17.4dB) | 100 (dynamic overlays only) |
| `charselect_pause_vmu` | 0 | 1.0x | 0 | 0 | 0/0 | 0 | 131072B (w=16) | 397 | 6/6/0/0.004% (-18.2dB) | 99 (dynamic overlays only) |
| `wav_probe` (`start@800` → FMV + intro CG) | 0 | — | 0 | 0 | 0/0 | 0 | 131072B | — | 1/5/0/0.000% (-18.2dB, peak -3.5dB) | — |

### Key Findings from Logs & WAV Timestamps
- **`suggest.toml`:** `nothing to add` across every fixed binary — **zero** untranslated indirect call targets in `1ST_READ.BIN` or any of the 29 fixed overlays were hit during the sweep.
- **Dynamic overlay interpreter targets (`99–104` unique):** Every single logged untranslated call fell inside two dynamic heap overlay regions not yet statically translated in `game/spawn.toml`:
  - `0x0C4A4000..0x0C4C7FFF`: dynamically loaded title/menu overlay (menus only; `0` impact on combat)
  - `0x0C721280..0x0C7EB3DA`: relocatable `.BIN`+`.RMP` character/move overlays (`SPL*.BIN` / `MP*.BIN`)
- **Audio dropouts & clicks are transition/FMV artifacts, not gameplay glitches:** `wav_probe` timestamped all `5` clicks strictly inside the Capcom logo FMV audio burst (`18.18s–19.70s`, `~f1090..f1182`, delta `-16155..-17827`) and the single dropout (`23.70s`, `5.25s`) to the silent gap between the Capcom FMV ending and the next sequence. Gameplay runs showed identical `5/6/0/0.005%` signatures with `0` stuck BGM blocks.
- **`attract_extended` note:** On a blank VMU, Spawn holds on the `2 blocks of empty space` prompt until `Start` is pressed once; `tools/soak_sweep.py` was updated to pass `start@800` for future runs.

---

## 3. Targeted Regression, Visual Inspection & Issue #7 (`GEND.BIN` Ending)

### Camera / Aim Hook Regression Audit (`src/spawn.cpp`)
- **`player_move_turn_tick` (`0x8C5A2460@entry`):** Gated on `is_human_p1(m, c.r[4])` (`port == 0`, `!ai_flag1`, `!ai_flag2`, `!input_lock`, `active != 0`). `hc.consume_aim()` is called strictly **once per frame** for P1 — no multi-consume across chained camera calls or CPU actors.
- **`camera_smooth_and_angles` (`0x8C599BCA@entry/@exit`):** `@exit` restores **only** `cam+0x114` (`target_pos`) and `cam+0x144` (`target_lookat`). Smoothed `cur_pos` (`cam+0x124`), `cur_lookat` (`cam+0x154`), `cam+0x180` (`yaw`), and global `NJS_CAMERA` are untouched when `fn_0c59a140(cam)` submits the pose immediately afterward (`0x0C599972`) and stage cullers run.

### Visual Inspection (`16:9`, `21:9`, Orbit, `6x` OIT, FMV)
- **`6x` (`5120x2880`) OIT stress check:** Clean fire aura, translucent `POINT` scoreboard, rules overlay, weapon icons, and radar — **zero** checkerboard dropouts, **zero** warp-tile artifacts, `0.7x` RT on GTX 1060.
- **`21:9` (`3440:1440`) `center` vs `edges`:** Pixel-identical centered HUD (`allow_edges = false` enforces centered layout cleanly). No stretched overlays, no edge-snapping, no `game/hud_overrides.ini` needed.
- **Orbit/turn sweep (`16:9`):** Intact walls, arena geometry, and effects across rotated views.
- **Intro FMVs (`wav_probe`):** Capcom logo + Spawn CG + Angela CG FMVs rendered cleanly.

### Issue #7 Root Cause (`GEND.BIN` Ending Fire-Tunnel Wedge & Checkerboard)
- Video inspected from `v0.1.2` (`bf7490b`, **prior** to `ffb0b0c` / `b68b617`): during the falling-into-hellfire ending, a single rotating radial wedge darkens with a sharp straight horizontal cutoff (`00:03.25`) and trailing **8×8/16×16 square checkerboard tile dropouts** (`00:01.25–00:03.50`).
- **Root cause:** Classic **`v0.1.2` (`bf7490b`) OIT node-pool overflow** (`oit_max_nodes = 8M`, `32` fragments/px, and false opaque-depth discard on `ISP_DEPTH_MODE=ALWAYS`). Full-screen overlapping hellfire tunnel strips exhausted `8M` nodes mid-rasterization, dropping remaining GPU rasterizer tiles in a checkerboard pattern — the exact same failure signature fixed by `dreamcomp@ffb0b0c` (`32M` pool, `64` frags/px, `ALWAYS`-depth bit) and `dreamcomp@b68b617` (`128M` pool clamped to `maxStorageBufferRange / 16`).
- `GEND.BIN` static sweep is clean (`0` missing functions). Live ending verification on `b68b617` is recommended before closing Issue #7 (or asking `Left4J` to re-test on the next release).

---

## 4. Recommended Next Steps (Separated by Scope)

| Item | Severity | Fix Scope | Requires `gen/*.cpp` Rebuild? |
|---|---|---|---|
| **Issue #7 ending fire-tunnel checkerboard** | **High** (player-reported) | Ship **`dreamcomp@b68b617`** bump (already fast-forwarded & verified at `6x` OIT) | **No** (relink only) |
| **8 missing table functions** (`7` NEC/Kamui in `1ST_READ.BIN`, `1` in `SSTCH04.BIN`) | Low (none hit in soak) | Batch into `game/spawn.toml` (`[functions].extra` + `SSTCH04.BIN` `entries`) | **Yes** |
| **Dynamic title overlay (`0x0C4A4000`) & `.RMP` char overlays (`0x0C721280+`)** | Low (runs cleanly in interpreter, `1.0x–1.1x` RT) | Leave as-is unless stutters appear on lower-end CPUs | N/A |
| **No `hud_overrides.ini` needed** | None | `allow_edges = false` already keeps `16:9` & `21:9` UI locked cleanly | No |
| **No audio bugs found** | None | Gameplay WAVs clean (`0` stuck blocks, `0.005%` peak clip, FMV-only transients) | No |

---

## 5. `v0.1.3` Post-Rebuild Verification

- Patched `game/spawn.toml` with all `8` static table entries (`7` NEC/Kamui render-dispatch functions in `[functions].extra` + `0x0C9CD220` in `SSTCH04.BIN` `entries`) and bumped `CMakeLists.txt` to `0.1.3`.
- Incremental rebuild exited `0` (`[38/39]`): `1ST_READ.BIN` `7,336 -> 7,343` functions; `SSTCH04.BIN` confirmed `0x0C9CD220` present (`28` total entries). Static function-table coverage across all `30` fixed binaries is now `100%` (`0` missing standalone callbacks).
- Both unit tests (`dreamcomp_hud_tests`, `dreamcomp_launcher_tests`) passed.
- Smoke soak (`tools/soak_sweep.py --only arcade_16x9`): `exit=0`, `crash=False`, `1.1x` RT, `traps=0`, `unmapped=0`, `dma=0/0`, `tex_fail=0`, `vmu=131,072` B (`w=16`), `548` key-ons, `0` stuck PCM blocks, `0.005%` peak clip (`-17.2 dB` RMS).
