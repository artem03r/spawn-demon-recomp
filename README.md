# Spawn: In the Demon's Hand: Recompiled

A clean-room static recompilation of **Spawn: In the Demon's Hand** (Capcom, USA `T1216N` V1.000) for Windows x64, built on [dreamcomp](dreamcomp/README.md).

> [!IMPORTANT]
> **No copyrighted game data is included in this repository.**
> You must supply your own legally owned **Spawn: In the Demon's Hand (USA)** disc image (`.cue`, `.gdi`, or `.chd`) to configure, build, and play.

---

## Features & Architecture

- **Static SH-4 Recompilation & External Overlays:** Translates `1ST_READ.BIN` plus 29 fixed-base SH-4 overlays (`MOVIE.BIN`, `GGAM.BIN`, `GEND.BIN`, `EFFMAIN.BIN`, `SST_BASE.BIN`, and 24 `SST*.BIN` stage overlays) to native x86-64 C++ via `dreamcomp` and `clang-cl` + Ninja (`0` untranslated fixed-overlay calls, `2.4x` real-time headless throughput across 5495 gameplay frames).
- **Vulkan 1.3 Renderer & True 16:9 Hor+ Widescreen:** Hardware-accelerated PowerVR2 (PVR) rendering with 1x–8x internal resolution scaling, **60 FPS** default output (optional Auto / 120 FPS frame interpolation), Sofdec YUV422 FMV decoding (`TEXT_CONTROL` stride + UV normalization), content-hashed `TextureCache` + 64-entry `VkImage` recycle pool + IEEE-754 fast fog table (`p90` 13.06 ms at 3x combat), guarded `njSetAspect` Hor+ widescreen (`0x8C017C58` / `0x8C017F20` up to 32:9), and centered 4:3 HUD/menu correction (`F2` / `F3`).
- **Phase 02 Verified Audio & VMU Saves:** Full AICA `DTPK` SFX and CRI `ADX` music/voice playback verified without clipping across menus and live 3D combat, plus automatic VMU system-file creation and load support.
- **RmlUi Launcher & In-Game Overlay:** Custom full-bleed dark obsidian, hellfire crimson, and necroplasm emerald launcher (`--launcher`) and live in-game Options Menu (`F1` / `Escape` / gamepad `Select`), plus HUD anchor editor (`F2` outlines / `F3` list).
- **Twin-Stick / Mouse Aim Camera, Analog Movement & 4-Player Local Support:** Full 4-port Maple SDL3 gamepad support with **Left Analog Stick** movement mapped via `pad_pack_analog`, non-overlapping Spawn **`WASD + Mouse`** preset (`LMB` = Fire/Attack `X`, `Space` = Jump `A`, `RMB` = Lock-off/Camera `L`, `Shift` = Item `B`, `Q` = `Y`, `E` = `R`), and optional Twin-Stick / Mouse Aim Camera (`twin_stick_camera = 1` default): `WASD` / Left Stick / D-Pad runs while **Mouse X** (`Alt+M` capture toggle) or **Right Stick X** simultaneously orbits the camera horizontally (auto-clearing combat lock-on when manual aim moves). Vertical pitch look is locked **Off** by default (`vertical_camera = false`); enable **Vertical camera** to allow bounded pitch bias with Right Stick / Mouse Y. Set `twin_stick_camera = 0` (or select **Classic** in RecompLauncher) to revert to original Dreamcast trigger/D-pad turning.

---

## Requirements (Windows x64)

- **OS:** Windows 10 or Windows 11 (x64)
- **GPU:** Vulkan 1.3-capable graphics driver
- **Build Tools (for building from source):**
  - Visual Studio 2022 (Desktop development with C++ + Clang/LLVM `clang-cl` component)
  - Ninja (`winget install Ninja-build.Ninja`)
  - Khronos Vulkan SDK (`winget install KhronosGroup.VulkanSDK`)
  - Python 3.12+
  - Your own **Spawn: In the Demon's Hand (USA, T1216N)** disc image (`.cue` + `.bin`, `.gdi`, or `.chd`)

---

## Quick Start (Building from Source)

Run all commands from the repository root in a PowerShell terminal:

```powershell
# 1. Fetch SDL3 dependencies into dreamcomp/.deps/
python dreamcomp/tools/dc.py deps

# 2. Verify your USA disc image (T1216N) and extract 1ST_READ.BIN + overlays locally (git-ignored)
python dreamcomp/tools/dc.py setup . --disc "C:/path/to/Spawn - In the Demon's Hand (USA).cue"

# 3. Configure and build spawn-recomp.exe (clang-cl + Ninja)
python dreamcomp/tools/dc.py build .

# 4. Launch the game
python dreamcomp/tools/dc.py run . --window
```

You can also double-click `build/game/spawn-recomp.exe` directly to open the built-in RmlUi launcher, or launch it via **RecompLauncher** using `recomplauncher.json`.

---

## Configuration & Settings

When launched standalone, settings and VMU saves are stored at:

```text
%APPDATA%/dreamcomp/spawn/settings.ini
```

When launched through **RecompLauncher**, settings and VMU saves are stored in the launcher-managed `{data}` directory (`--settings {data}/settings.ini`).

### Controls & Hotkeys

| Input | Action |
|---|---|
| `F1` / `Esc` / Gamepad `Select` | Toggle the in-game Options Menu (`General`, `Controls`, `Graphics`, `Sound`) |
| `F2` / `F3` | Open the in-game HUD anchor editor (`F2` visual outlines, `F3` per-piece list) |
| `V` / Gamepad `R3` | Cycle **Camera zoom** preset live in game (`Default` -> `Far` -> `Wide` -> `Close`) |
| `Alt+M` | Toggle relative mouse capture in game when **Mouse aim** is enabled |
| `Alt+Enter` | Toggle borderless fullscreen |

In **Controls -> Edit Profile**, you can bind individual keyboard keys, mouse buttons, or controller inputs across up to 4 local player ports, enable **Mouse aim**, or click **`WASD + Mouse`** for Spawn's non-overlapping preset (`LMB` Fire/Attack `X`, `Space` Jump `A`, `RMB` Lock-off/Camera `L`, `Shift` Item `B`, `Q` `Y`, `E` `R`, `WASD` Move):

- **Twin-Stick / Mouse Camera (`twin_stick_camera = 1`, default):** `WASD`, Left Analog Stick, or D-Pad moves the character while **Mouse** (when **Mouse aim** is On; `Alt+M` toggles capture) or **Right Stick** simultaneously turns the character/camera horizontally (clearing combat auto-lock while aiming manually). **Vertical camera (`vertical_camera = false`, default):** Off locks the view to horizontal turning only and hides **Invert Y-axis**; turn **Vertical camera** On in **General** or **Controls -> Edit Profile** to allow bounded vertical pitch look (and reveal **Invert Y-axis**, `invert_y = true`).
- **Classic Dreamcast Aim Mode:** Set `twin_stick_camera = 0` in `settings.ini` (or pass `--set twin_stick_camera=0`) to disable the camera hook and revert to original Dreamcast trigger/D-pad turning.
- **Camera Zoom (`camera_zoom = default`):** Select **Close** (`0.80x`), **Default** (`1.00x`), **Far** (`1.25x`), or **Wide** (`1.50x`) in **General -> Camera zoom**, or press **`V`** / gamepad **`R3`** (Right Stick click) in game to cycle live. Scaling runs before Mode 0 wall collision (`0x8C59A8C0`) and respects Mode 1 lock-on wall contact so zooming out stays inside tight arenas.
- **Unlock All Characters (`unlock_all_characters = false`, opt-in):** Toggle under **General -> Unlock all characters** to unlock the full playable roster in live RAM immediately (`0x0CFE01B4` / `0x0CFE01B8`) without touching your VMU save mirror (`0x0CFF9090` / `0x0CFF9094`). Turning it back **Off** restores your real VMU progression.
- **Frame Rate Default:** Defaults to **60 FPS** (original Dreamcast cadence without frame blending). Switch to **Auto** or **120** under **General -> Frame rate** if desired (applies on next start).

---

## Clean-Room Policy & Verification

This repository enforces strict clean-room hygiene:
- `.gitignore` blocks all disc images (`*.cue`, `*.gdi`, `*.chd`, `*.iso`, `*.bin`), extracted binaries (`game/extracted/`), local builds (`build/`), and VMU dumps (`*.vmu`, `*.vms`, `*.vmi`).
- A Git `pre-commit` hook runs `dreamcomp/tools/audit.py` to reject any staged copyrighted assets or disc signatures.
- GitHub Actions CI (`.github/workflows/build-windows.yml`) runs clean-room asset/doc audits, `recomplauncher.json` schema validation, and `dreamcomp` engine unit tests without any copyrighted game files.

---

## Documentation

- [docs/PLAN.md](docs/PLAN.md) — Porting phases, constraints, and verified checkpoints
- [docs/GAME-INTERNALS.md](docs/GAME-INTERNALS.md) — Measured disc identity, memory layout, and binary facts
- [docs/findings/phase-00.md](docs/findings/phase-00.md) — Phase 00 binary survey and projection/input analysis
- [docs/findings/phase-04-camera.md](docs/findings/phase-04-camera.md) — Phase 04 pad, entity, and camera reverse-engineering spec

---

## License

Licensed under the **GNU General Public License v2.0** — see [LICENSE](LICENSE).
