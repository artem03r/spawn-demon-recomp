# Spawn: In the Demon's Hand Recompiled

[![Get it on RecompLauncher](docs/screenshots/recomplauncher-badge.svg)](https://recomplauncher.com/)

A native Windows x64 PC port of Capcom's Dreamcast arena shooter: play the full arcade and multiplayer roster with widescreen up to 32:9, high-resolution Vulkan rendering with per-pixel translucency and opt-in SMAA/SSAO/HD UI upscaling, optional casual RetroAchievements, modern twin-stick and mouse camera controls, live camera zoom, and 4-player local support.

| | |
| --- | --- |
| ![Title screen](docs/screenshots/title.jpg) | ![Full unlocked character select roster](docs/screenshots/char-select.jpg) |
| ![Arcade Mode combat on Stage 1](docs/screenshots/combat-arcade.jpg) | ![Arena firefight with visual effects](docs/screenshots/combat-action.jpg) |
| ![Battle Royal in the sewer arena](docs/screenshots/battleroyal-sewer.jpg) | ![Sewer arena Battle Royal pickup](docs/screenshots/battleroyal-cheese.jpg) |
| ![True 21:9 ultrawide gameplay with centered HUD](docs/screenshots/ultrawide-21x9.jpg) | ![Arena battle with purple lightning effects](docs/screenshots/demo-arena.jpg) |
| ![Graphics tab with opt-in SMAA, SSAO, and HD UI upscaling](docs/screenshots/graphics-enhancements.jpg) | ![Achievements tab with casual RetroAchievements sign-in](docs/screenshots/retroachievements.jpg) |

> [!IMPORTANT]
> **No copyrighted game data is included in this repository or its releases.**
> Bring your own legally owned copy of **Spawn: In the Demon's Hand** (USA, `T1216N` V1.000) as a `.cue` + `.bin`, `.gdi`, or `.chd` disc image to play or build from source.

## Key features

- **True widescreen up to 32:9** — Expands the 3D arena view horizontally while keeping menus, portraits, and gameplay HUD cleanly proportioned and centered.
- **High-resolution Vulkan rendering** — Scale internal resolution from `1x` (480p) up to `8x` (3840p) with hardware-accelerated PowerVR2 rendering and per-pixel order-independent transparency (OIT) for clean translucent skyboxes, smoke, flames, and UI overlays.
- **Opt-in Graphics enhancements (default Off)** — Enable **SMAA 1x** anti-aliasing, depth-based **SSAO**, and clean-room **HD UI texture upscaling** live from the compact **Graphics** tab without changing stock rendering by default.
- **Crisp native pacing** — Runs at the original 60 FPS Dreamcast cadence with no forced frame blending, plus selectable **Match display** or **Exact 59.94 Hz** frame timing.
- **RetroAchievements (Casual / Softcore mode, opt-in)** — Connects directly to [RetroAchievements GameID 3764](https://retroachievements.org/game/3764) (`T1216N` V1.000) via `elripalda/RecompAchievements` and `rcheevos`. Off by default (zero network traffic and zero frame overhead when disabled), token-only sign-in (never saves plaintext passwords to `settings.ini`), and non-blocking corner unlock toasts.
- **Twin-stick & mouse camera controls** — Run with `WASD`, Left Analog Stick, or D-Pad while orbiting the camera horizontally with Mouse X or Right Stick X. Auto-clears combat lock-on during manual turns, or switch back to **Classic** Dreamcast turning at any time.
- **Horizontal-locked camera & optional vertical look** — Vertical camera look starts **Off** by default to prevent accidental thumb drift; enable **Vertical camera** to unlock bounded pitch look and **Invert Y-axis**.
- **Live camera zoom** — Switch between **Close** (`0.80x`), **Default** (`1.00x`), **Far** (`1.25x`), and **Wide** (`1.50x`) in settings or cycle mid-match with `V` / `R3`. Wall collision stays respected in tight arenas.
- **Opt-in Unlock All Characters** — Flip a single toggle in **General** to unlock the full playable roster in memory without modifying your VMU save file. Turn it back **Off** to restore your real progression.
- **4-player local multiplayer** — Full 4-port SDL3 gamepad support with analog stick movement and per-port remappable keyboard, mouse, and controller bindings.
- **Authentic audio, FMVs & VMU saves** — Full sound effects, CRI ADX music and voice playback, Sofdec video decoding, and automatic VMU save-file creation and persistence.
- **Built-in launcher & in-game overlay** — Configure graphics, sound, controls, and gameplay options from the desktop launcher or live inside the game (`F1` / `Esc` / `Select`).

## Quick start

### Option 1: RecompLauncher (Recommended)

Install and manage updates automatically through [RecompLauncher](https://recomplauncher.com/). The repository includes a verified [recomplauncher.json](recomplauncher.json) manifest configured to launch straight into the game (`"opens": "game"`) with `"retroachievements": true` — point it at your USA `T1216N` disc image and press Play.

### Option 2: Standalone release

1. Download the latest Windows x64 ZIP from [GitHub Releases](https://github.com/artem03r/spawn-demon-recomp/releases/latest).
2. Extract the ZIP to a folder of your choice.
3. Run `spawn-recomp.exe` to open the built-in launcher.
4. Select your **Spawn: In the Demon's Hand (USA, `T1216N`)** `.cue`, `.gdi`, or `.chd` disc image and launch.

Standalone settings and VMU saves are stored in:

```text
%APPDATA%/dreamcomp/spawn/settings.ini
```

When launched through RecompLauncher, settings and saves stay inside the launcher-managed `{data}` folder.

## Controls & hotkeys

| Input | Action |
| --- | --- |
| `F1` / `Esc` / Gamepad `Select` | Open the in-game Options Menu (`General`, `Controls`, `Graphics`, `Sound`, `Achievements`) |
| `V` / Gamepad `R3` | Cycle **Camera zoom** live (`Default` -> `Far` -> `Wide` -> `Close`) |
| `Alt+M` | Toggle mouse capture in game when **Mouse aim** is enabled |
| `Alt+Enter` | Toggle borderless fullscreen |
| `F2` / `F3` | Open the in-game HUD anchor editor (`F2` outlines, `F3` list) |

In **Controls -> Edit Profile**, you can bind custom keyboard, mouse, or controller inputs per player port, or pick the built-in **`WASD + Mouse`** preset:

- **Move:** `WASD` (or Left Analog Stick / D-Pad)
- **Camera turn:** Mouse X (or Right Stick X)
- **Fire / Attack (`X`):** Left Mouse Button
- **Jump (`A`):** `Space`
- **Lock-off / Camera (`L`):** Right Mouse Button
- **Item (`B`):** `Shift`
- **Action (`Y` / `R`):** `Q` / `E`

To use the original Dreamcast trigger/D-pad turning instead of twin-stick/mouse camera, switch **Twin-Stick / Mouse Camera** to **Classic** in RecompLauncher or set `twin_stick_camera = 0` in `settings.ini`.

## Project status

The game is playable from start to finish with Arcade, Boss Attack, and Battle Royal modes, full audio/FMV playback, and VMU saves working on Windows x64 (Vulkan 1.3).

- **100% static coverage** across `1ST_READ.BIN` and all 29 fixed-base SH-4 overlays (`0` untranslated fixed-overlay calls in soak testing).
- **Automated QA & soak verified** across `16:9`, `21:9` (`3440:1440`), camera orbit sweeps, character select, pause/VMU persistence, and `6x` (`5120x2880`) OIT stress testing — zero crashes, zero traps, zero unmapped accesses, and clean audio checks.
- See [docs/findings/soak-audit.md](docs/findings/soak-audit.md) for the full automated audit, [docs/PLAN.md](docs/PLAN.md) for milestones, [docs/GAME-INTERNALS.md](docs/GAME-INTERNALS.md) for disc/memory layout notes, [docs/findings/phase-00.md](docs/findings/phase-00.md) for the initial binary survey, and [docs/findings/phase-04-camera.md](docs/findings/phase-04-camera.md) for camera reverse-engineering notes.

When reporting an issue, please include your release version, GPU and driver version, internal resolution scale, aspect ratio, and the stage or mode where the problem occurred.

## Build from source

Requirements on **Windows 10 / 11 (x64)**:
- Vulkan 1.3-capable GPU and driver
- Visual Studio 2022 (Desktop development with C++ + Clang/LLVM `clang-cl` component)
- Ninja (`winget install Ninja-build.Ninja`)
- Khronos Vulkan SDK (`winget install KhronosGroup.VulkanSDK`)
- Python 3.12+
- Your own **Spawn: In the Demon's Hand (USA, `T1216N`)** disc image

Run from the repository root in PowerShell:

```powershell
# 1. Fetch SDL3 dependencies into dreamcomp/.deps/
python dreamcomp/tools/dc.py deps

# 2. Verify your USA disc image (T1216N) and extract local binaries (git-ignored)
python dreamcomp/tools/dc.py setup . --disc "C:/path/to/Spawn - In the Demon's Hand (USA).cue"

# 3. Configure and build spawn-recomp.exe (clang-cl + Ninja)
python dreamcomp/tools/dc.py build .

# 4. Launch the game
python dreamcomp/tools/dc.py run . --window
```

This repository enforces strict clean-room hygiene via `.gitignore`, a local pre-commit hook (`dreamcomp/tools/audit.py`), and GitHub Actions CI (`.github/workflows/build-windows.yml`) so no disc images, extracted binaries, VMU dumps, or large binary assets are ever committed.

## Credits and license

Built on [dreamcomp](https://github.com/artem03r/dreamcomp) and the Dreamcast static recompilation ecosystem. Thanks to upstream contributors and testers for bug reports and gameplay feedback. RetroAchievements support powered by RetroAchievements (`retroachievements.org`) via `elripalda/RecompAchievements` and `rcheevos`.

AI-assisted coding tools were used during development. The project uses automated soak sweeps, audio analysis, unit tests, and gameplay captures to verify behavior.

Source code is licensed under the **GNU General Public License v2.0** — see [LICENSE](LICENSE). Third-party components retain their own licenses. This is an unofficial fan project and is unaffiliated with Capcom, Sega, or Todd McFarlane Productions.

## My other Dreamcast PC Recompilation projects

- **Spawn: In the Demon's Hand Recompiled** — https://github.com/artem03r/spawn-demon-recomp
- **Jet Grind Radio Recompiled** — https://github.com/artem03r/jgr-recomp
- **Sword of the Berserk: Guts' Rage Recompiled** — https://github.com/artem03r/berserk-recomp
- **Seaman Recompiled** — https://github.com/artem03r/seaman-recomp
- **Alien Front Online Recompiled** — https://github.com/artem03r/alien-front-recomp
- **Frame Gride Recompiled** — https://github.com/artem03r/frame-gride-recomp
- **dreamcomp (shared Dreamcast recompilation framework)** — https://github.com/artem03r/dreamcomp
