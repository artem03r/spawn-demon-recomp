# Spawn: In the Demon's Hand -- Port Plan

## Standing Constraints

- **Clean-room repository:** No game data, disc images, extracted binaries, or generated C++ (`gen/`) in git ([dreamcomp/docs/LEGAL.md](../dreamcomp/docs/LEGAL.md)). Pre-commit audit hook installed via `dreamcomp/tools/audit.py`.
- **One verified change at a time:** Enhancements live behind settings and are enabled only after verification.
- **Display & pacing integrity:** No forced stretching or black-bar workarounds; high frame rate must never alter Dreamcast game logic rate.

## Phases

| Phase | Entry Gate | Exit Criteria (Visible Behaviour) | Status |
|---|---|---|---|
| 00 Survey | USA disc (`T1216N`) present | Identity, SHA-1/SHA-256, memory map, dynamic overlay table, and `njSetAspect` projection addresses recorded | Done |
| 01 Boot | `game/spawn.toml` builds | Title screen and menus reachable in `1ST_READ.BIN`; 0 untranslated / 0 unmapped over 1800 frames; Sofdec YUV422 FMVs clean via `TEXT_CONTROL` stride fix | Done |
| 02 Audio | Phase 01 | AICA SFX (`DTPK` banks) and CRI ADX music/voice lines audible without clipping (`audio_check.py` verified across menus + 3D combat) | Done |
| 03 Full Play | Phase 02 | 29 fixed-base SH-4 overlays (`MOVIE.BIN`, `GGAM.BIN`, `GEND.BIN`, `EFFMAIN.BIN`, `SST_BASE.BIN`, 24x `SST*.BIN`) statically recompiled via `[[relocations]] file` (`0` untranslated fixed-overlay calls, `2.4x` real-time headless throughput); `.RMP`-relocated `SPL*`/`MP*` handled via `devinterp`; Arcade gameplay & VMU saves verified | Done (Arcade verified; Battle Royal multi-mode check in progress) |
| 04 Enhancements | Phase 03 | True 16:9 Hor+ widescreen (`0x8C017C58` / `0x8C017F20` guarded scale patch), HUD anchoring, 60/120 FPS pacing, optional Twin-Stick / Mouse Aim camera hook ([phase-04-camera.md](findings/phase-04-camera.md)) | Done (live hook runtime proof + HUD polish in progress) |

## Decisions

| Date | Decision | Options | Why | By |
|---|---|---|---|---|
| 2026-12-17 | Target USA V1.000 (`T1216N`) as primary disc | USA / JP / EU | Single primary English retail release; matches public `T1216N` widescreen cheat baseline | team |
| 2026-12-17 | Boot `1ST_READ.BIN` first in Phase 01, defer dynamic overlay translation to Phase 03 | Monolithic boot vs. staged overlay support | `1ST_READ.BIN` owns startup, Shinobi/Kamui, menus, and `njSetAspect` (`0x8C017C58` / `0x8C017F20`), while `GGAM.BIN`/`EFFMAIN.BIN`/`SST*`/`SPL*`/`MP*` load into `0x0C458000..0x0CE60000` during gameplay | disc-analyst |
| 2026-12-17 | Use `{data}/settings.ini` under RecompLauncher | `%APPDATA%` vs. `{data}` | Meets RecompLauncher portable data rules while keeping `%APPDATA%/dreamcomp/spawn` for standalone runs | release-ui |
| 2026-12-17 | Support `[[relocations]] file` external overlays in `dreamcomp` | `devinterp` fallback vs. static `overlay = true` units | Cut untranslated call targets from `239,574` to `41,092` (and `0` across all 29 fixed-base overlays), lifting 5495-frame headless speed from `1.7x` to `2.4x` real time | disc-analyst / boot-eng |

## Verified Checkpoints

| Date | Port Commit | dreamcomp Commit | What Was Confirmed |
|---|---|---|---|
| 2026-12-17 | initial | `3a12c25` | `1ST_READ.BIN` (`1,220,228` B, SHA-1 `17b6e0022558b8132c94fad22f53ad0dae7cc26d`), overlay inventory, and `0x8C017C58`/`0x8C017F20` projection constants verified on `T1216N`; `audit.py assets` clean |
| 2026-12-17 | Phase 01–02 | `3a12c25` + `TEXT_CONTROL` stride fix | `1800`-frame boot (`1349` PVR renders, `0` untranslated, `0` unmapped); `TEXT_CONTROL` (`0x005F80E4`) stride-width + UV normalization fixed `CAPCOM.SFD` and intro FMV green band/striping (`483` decoded, `0` failed textures); `5495`-frame `audio_check.py` verified clean menu & 3D combat ADX/DTPK audio |
| 2026-12-18 | Phase 03–04 | `3a12c25` + external overlays | `29` fixed-base SH-4 overlays statically compiled (`0` untranslated fixed-overlay calls, `41,092` heap `.RMP` only, `0` unmapped, `0` traps, `38.90 s` / `2.4x` real time over `5495` frames); Hor+ 16:9 widescreen (`225,703` HUD primitives anchored) and Twin-Stick / Mouse Aim camera hooks (`0x8C5A2460`, `0x8C599BCA`) compiled and captured cleanly |
