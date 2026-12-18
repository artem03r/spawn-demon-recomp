# Phase 04 Camera & Aim Analysis (`independent_aim = true` Design)

Static SH-4 disassembly of `1ST_READ.BIN` (`0x8C010000..0x8C139E84`) and `GGAM.BIN` (`0x8C558000..0x8C5F9DD0`) on USA retail `T1216N` V1.000 (`sha1 17b6e0022558b8132c94fad22f53ad0dae7cc26d`). All `[hooks]` candidate addresses below are verified function entries in `spawn_reloc_8c558000.functions.json`.

---

## 1. Dreamcast Pad -> Entity Input Pipeline

1. **Hardware Maple poll (`1ST_READ.BIN` `0x8C024640`):**
   - Calls `pdGetPeripheral` (`0x0C0D2A88`) on Maple ports `0, 6, 12, 18` (`P1..P4`), caching the active `PDS_PERIPHERAL*` in `0x0C206084` / `0x0C206080`.
   - `0x8C0242E2` packs Dreamcast `PDS_PERIPHERAL.on` (`+0x08`) into Spawn's 16-bit internal button mask in `0x0CFE0020[0..3]` (`uint16_t[4]`):
     - `0x8000`: Start (`DC 0x0008`)
     - `0x2000`: Up (`DC 0x0010`)
     - `0x1000`: Down (`DC 0x0020`)
     - `0x0800`: Left (`DC 0x0040`)
     - `0x0400`: Right (`DC 0x0080`)
     - `0x0200, 0x0100, 0x0080, 0x0040, 0x0020, 0x0010`: 6 remappable face/trigger slots (`0x0020` / `0x0010` receive `PDD_DGT_KL` `0x00020000` / `PDD_DGT_KR` `0x00010000` when `0x8C0241D4` detects a standard DC pad).
   - `0x8C024502` passes `0xBC00` (Start + D-pad) unchanged and remaps `0x03F0` via the per-port table at `0x0CFF9050[port * 6]` (`uint16_t`), writing `0x0CFE0500[0..3]`.
   - `0x8C024720` computes per-frame held/edge states (`0x0CFE0508`/`0x0CFE0518`); `0x8C010848` (`0x8C010980`) copies `0x0CFE0518[0..3]` -> **`0x0CFE00C0[0..3]`** (`uint16_t[4]`) during live play (attract playback `0x8C03B0A0` at `0x8C03B0B4` overwrites `0x0CFE00C0` from demo data at `0x0C2DE920`).
   - Note: `0x8C5A2A38` consumes only Spawn's 16-bit pad mask (`0x0CFE00C0`), not continuous analog stick axes.

2. **Per-Entity Pad Copy (`GGAM.BIN` `0x8C5A13A0` -> `0x8C5A1408`):**
   - Called every gameplay frame from `0x8C596060` (`0x8C596EAE`).
   - `0x8C5A13A0` iterates `slot = 0..7` over the `0x1000`-stride `Entity` array at `*(uint32_t*)(*(uint32_t*)0x0C458004 + 4)` and calls `0x8C5A1408(entity, slot)` on active slots (`*(uint8_t*)entity != 0`).
   - `0x8C5A1408` shifts `entity + 0x00E4` -> `entity + 0x00E6` (`prev`), checks input-lock/AI flags (`+0x0782`, `+0x0691`, `+0x01D5`; note `+0x081B` is only consulted inside the `+0x0782` demo sub-branch and is non-zero on live P1), reads `port = *(uint16_t*)(entity + 0x00B2)` (`0..7`), copies `*(uint16_t*)(0x0CFE00C0 + port * 2)` into `entity + 0x00E4`, and updates the unpacked action masks at `entity + 0x012C..0x0138` (`0x0200 -> 0x01`, `0x0100 -> 0x02`, `0x0080 -> 0x04`, `0x0040 -> 0x08`).
   - Query helpers: `0x0C5A0EE0(entity, mask)` tests `entity + 0x012C` (`held`); `0x0C5A0EF4(entity, mask)` tests `entity + 0x0130` (`pressed`).

---

## 2. Verified Structs, Offsets, and Angle Format

### Game Manager Root (`0x0C458004`)

| Address / Offset | Type | Role |
|---|---|---|
| `*(uint32_t*)0x0C458004` | `GameMgr*` | Active `GGAM.BIN` state pointer (nonzero when match is running; checked by `0x8C596060`) |
| `GameMgr + 0x04` | `Entity*` | Base of 8-slot `Entity` array (`stride = 0x1000`) |
| `GameMgr + 0x14` | `void*` | Match sub-state pointer (`*(int32_t*)(ptr + 0x10) < 0` when inactive, `0x8C5E7A1C`) |
| `GameMgr + 0x44` | `uint8_t*` | Cutscene / event active byte (`!= 0` suppresses HUD/gameplay controls, `0x8C5E7A0A`) |

### Player / Actor `Entity` (`*(GameMgr + 0x04) + slot * 0x1000`, `slot = 0..7`)

| Offset | Type | Role |
|---|---|---|
| `+0x0000` | `uint8_t` | Active (`!= 0`) |
| `+0x0002` | `uint8_t` | `slot + 1` |
| `+0x0004` | `uint8_t` | Action state (`0, 1, 4, 6` allow normal move/turn in `0x8C5A2460`) |
| `+0x0048..+0x0050` | `float[3]` | World position (`x, y, z`) |
| `+0x0070` | `int32_t` | **Facing / aim yaw** (16-bit BAMS in low word `0..0xFFFF`, `0x10000 = 2π` rad; `+` turns CCW/left, `-` turns CW/right; passed directly to `njRotateY` at `0x8C59A2A0`) |
| `+0x00AC` | `uint8_t` | Character / state ID (indexes turn-speed table `0x0C5F8C14` at `0x8C5A2AE8`) |
| `+0x00B2` | `uint16_t` | Maple pad port (`0..3` for local humans; `> 7` skipped in `0x8C5A14C2`) |
| `+0x00D8` | `uint32_t` | Lock-on target `Entity*` (`0` = no target) |
| `+0x00E4` / `+0x00E6` | `uint16_t` | Current / previous Spawn 16-bit pad mask (`0x0400` Right, `0x0800` Left, `0x3C00` D-pad) |
| `+0x0108` | `uint16_t` | Pose/motion sub-mode (`0x0081` inverts L/R turn sign in `0x8C5A2B4C`) |
| `+0x012C..+0x0138` | `uint32_t[4]` | Unpacked action masks: `held`, `pressed`, `released`, `repeat` |
| `+0x01D0` | `int32_t` | **Desired / target yaw** (BAMS `0..0xFFFF`; synced from `+0x0070` at `0x8C5A2BC8` and committed at `0x8C598788` when `+0x042C == 0`) |
| `+0x01D5` / `+0x0691` | `uint8_t` | Non-human / AI control flags (`0` for human player) |
| `+0x0693` | `uint8_t` | Control mode bitfield (`bit 0 = 1`: 8-way camera-relative D-pad via `0x8C5A4BA0` + `cam->yaw`; `0`: tank/arcade turn on `entity + 0x0070`) |
| `+0x071C` | `uint32_t` | Back-pointer to this player's `Camera*` struct |
| `+0x0721` | `uint8_t` | Camera lock-on state flag (`0x8C5997A0` switches camera mode `0 <-> 1`) |
| `+0x0782` | `uint8_t` | Input lock flag (`!= 0` clears `entity + 0x00E4` in `0x8C5A1416`) |
| `+0x081B` | `uint8_t` | Demo comparison byte (only checked inside `+0x0782 == 170/70/64/20/16/12` branch; **non-zero on live P1 during normal play**, so do NOT check in `is_human_p1()`) |

### Camera Manager (`0x0C5FA0D4`) & Viewport `Camera` (`0x0C5FA0DC + vp * 0x01EC`)

| Address / Offset | Type | Role |
|---|---|---|
| `0x0C5FA0D4 + 0x00` | `uint16_t` | Split-screen mode (`0` = 1P full screen) |
| `0x0C5FA0D4 + 0x02` | `uint16_t` | Viewport count |
| `0x0C5FA0D4 + 0x04` | `uint16_t` | Active camera loop count in `0x8C599042` |
| `cam + 0x000A` | `uint16_t` | Camera mode index into `0x0C55F0D0` (`0` = `0x0C59AB0C` free-roam, `1` = `0x0C59AF60` lock-on) |
| `cam + 0x001C` | `uint32_t` | Target `Entity*` |
| `cam + 0x0114` / `+0x0124` | `float[3]` | Target / smoothed camera world position (`x, y, z`) |
| `cam + 0x0144` / `+0x0154` | `float[3]` | Target / smoothed camera look-at position (`x, y, z`) |
| `cam + 0x0180` | `int32_t` | **Camera yaw** (BAMS `0..0xFFFF`, `njArcTan2(lookat.x - pos.x, lookat.z - pos.z)` in `0x8C599BCA`) |
| `cam + 0x0184` | `int32_t` | **Camera pitch** (BAMS `0..0xFFFF`, `njArcTan2(lookat.y - pos.y, hypot(dx, dz))` in `0x8C599BCA`) |

---

## 3. How Turning & Camera Orbit Interact

Every frame inside `GGAM.BIN`:
1. **`0x8C5A2460` (`player_move_turn_tick`, `r4 = Entity*`):**
   - When `!(entity->flags_693 & 1)` (standard arcade turning), `0x8C5A2AE8..0x8C5A2BC8` reads `entity + 0x00E4 & 0x0C00` (Left/Right) and adjusts `entity + 0x0070` (`yaw`) by `turn_rate`, then sets `entity + 0x01D0 = entity + 0x0070`.
   - When `entity->flags_693 & 1` (camera-relative 8-way mode), `0x8C5A2A66` computes `0x8C5A4BA0(entity, entity->pad) + *(uint16_t*)(entity->cam + 0x0180) + 0x4000` and writes `entity + 0x01D0`.
2. **`0x8C5984C0` (`player_yaw_commit`, `r4 = Entity*`):**
   - When `entity + 0x042C == 0` (`0x8C598788`), copies `entity + 0x01D0` into `entity + 0x0070`. In lock-on state `4` (`0x8C5987D2`), computes `atan2` to `entity + 0x00D8` (`target`) and slews `entity + 0x0070` toward it at `0x05B0` BAMS/frame.
3. **`0x8C599042` -> `0x8C59994E(cam)` (`camera_viewport_tick`, `r4 = Camera*`):**
   - Runs `0x8C5997A0` (lock-on mode switch `0 <-> 1`), then the mode handler (`0x8C59AB0C` for mode `0`, `0x8C59AF60` for mode `1`), which transforms behind-the-shoulder offsets from `0x0C55F3E4` / `0x0C55F59C` through **`0x8C59A280`** (`njRotateY(*(int32_t*)(entity + 0x0070))`) into `cam + 0x0114` (pos) and `cam + 0x0144` (look-at).
   - `0x8C599BCA(cam + 0x0114)` smooths `cam + 0x0124` & `cam + 0x0154` and writes `cam + 0x0180` (`yaw`) and `cam + 0x0184` (`pitch`), then `0x8C59A140(cam)` submits the pose to Ninja.

**Result for `independent_aim = true`:**
- Updating **`entity + 0x0070`** and **`entity + 0x01D0`** (wrapped to `& 0xFFFF`) directly turns P1's aim *and* smoothly orbits the third-person camera behind P1 in mode `0` (`0x8C59AB0C`) — no separate camera-yaw override is needed for horizontal look!
- Optional vertical **pitch** (`aim_y`): apply a bounded Y offset (e.g. `cam_pitch_offset`, clamped to avoid clipping under terrain or overhead) to `cam + 0x0118` (camera pos Y, opposite sign) and `cam + 0x0148` (look-at Y) right before `0x8C599BCA` runs inside `0x8C59994E`, or after the mode handler (`0x8C59AB0C@exit`).
- **Suppression / P1 / Pause Guards (`0x8C5E79C0` + `0x8C5A1408`):**
  Apply aim delta ONLY when ALL hold:
  1. `game_mgr = m.read32(0x0C458004)` is nonzero.
  2. Not paused / fading / attract: `m.read8(0x0CFE21E3) != 2` and `m.read8(0x0CFE03D0) != 1` and `m.read8(0x0CFE016F) != 4`.
  3. Not in cutscene: `cutscene_ptr = m.read32(game_mgr + 0x44); cutscene_ptr == 0 || m.read8(cutscene_ptr) == 0`.
  4. Target entity is live human P1 (not CPU/attract/locked, and not locked-on when target lock owns facing):
     - `m.read16(entity + 0x00B2) == 0` (Maple port A / P1; optionally require `m.read16(0x0C5FA0D4) == 0` for 1P unsplit, or allow P1 in split-screen too since `entity + 0x00B2 == 0` identifies P1 cleanly)
     - `m.read8(entity + 0x0000) != 0` and `m.read8(entity + 0x0691) == 0` and `m.read8(entity + 0x01D5) == 0` and `m.read8(entity + 0x0782) == 0` (runtime-verified: do **not** require `+0x081B == 0`, as `+0x081B` is non-zero on live P1 during normal play)
     - `m.read32(entity + 0x00D8) == 0` (do not fight hard lock-on target tracking in `0x8C5987D2` when locked onto a target)

---

## 4. `[hooks]` Spec (`game/spawn.toml`) & C++ Hook Blueprint (`src/spawn.cpp`)

Every address below is a verified function entry in `spawn_reloc_8c558000.functions.json`:

```toml
[hooks]
"0x8C5A2460" = "player_move_turn_tick@exit"   # GGAM: Entity* in r4, after D-pad turn/move
"0x8C599BCA" = "camera_smooth_and_angles@entry" # GGAM: (cam + 0x0114) in r4, optional pitch Y offset
```

Optional pad-mask intercept (if mouselook is paired with strafe/WASD or right-stick mapping):
- `"0x8C5A1408" = "entity_pad_copy@exit"` (`Entity*` in `r4`, `slot` in `r5`) — lets P1 clear/remap `entity + 0x00E4` if needed.

### C++ Hook Blueprint (`PortInfo::independent_aim = true`)

```cpp
// In PortInfo kInfo:
//   p.independent_aim = true;  // enables Mouse Aim / Right Stick routing in host_controls()

namespace {

constexpr std::uint32_t kGameMgrPtrAddr   = 0x0C458004;
constexpr std::uint32_t kCamMgrAddr       = 0x0C5FA0D4;
constexpr std::uint32_t kCamVp0PosAddr    = 0x0C5FA0DC + 0x0114;  // cam[0].target_pos
constexpr std::uint32_t kStateByteAddr    = 0x0CFE016F;
constexpr std::uint32_t kFadeLockAddr     = 0x0CFE03D0;
constexpr std::uint32_t kPauseByteAddr    = 0x0CFE21E3;

float g_pitch_bias_y = 0.0f;  // optional vertical look offset in world units

bool is_gameplay_active(dream::Memory& m) {
    const std::uint32_t mgr = m.read32(kGameMgrPtrAddr);
    if (mgr == 0) return false;
    if (m.read8(kStateByteAddr) == 4 || m.read8(kFadeLockAddr) != 0 || m.read8(kPauseByteAddr) == 2) {
        return false;
    }
    const std::uint32_t cs = m.read32(mgr + 0x44);
    return cs == 0 || m.read8(cs) == 0;
}

bool is_human_p1(dream::Memory& m, std::uint32_t entity) {
    if (entity == 0 || m.read8(entity + 0x0000) == 0) return false;
    if (m.read16(entity + 0x00B2) != 0) return false;  // Maple port A (P1)
    if (m.read8(entity + kEntAiFlag1Off) != 0 || m.read8(entity + kEntAiFlag2Off) != 0) return false;
    if (m.read8(entity + kEntInputLockOff) != 0) return false;  // +0x081B is non-zero on live P1; omit it
    return true;
}

}  // namespace

DC_HOOK_EXIT(player_move_turn_tick) {
    // Wait: r4 was caller argument (Entity*); inspect saved entity or read slot 0 if r4 clobbered.
    // Note: in dream-translate, c.r[4] is preserved only if callee doesn't reuse r4 before rts!
    // Check generated wrapper or resolve P1 cleanly via *(GameMgr + 0x04) + 0 * 0x1000 / port==0:
    // Safer pattern: scan slot 0..3 or capture entity in @entry on 0x8C5A2460 (r4).
    const std::uint32_t mgr = m.read32(kGameMgrPtrAddr);
    if (!is_gameplay_active(m)) return;

    const std::uint32_t base = m.read32(mgr + 0x04);
    if (base == 0) return;

    std::uint32_t p1 = 0;
    for (std::uint32_t slot = 0; slot < 8; ++slot) {
        const std::uint32_t ent = base + slot * 0x1000u;
        if (is_human_p1(m, ent)) { p1 = ent; break; }
    }
    if (p1 == 0) return;
    if (m.read32(p1 + 0x00D8) != 0) return;  // lock-on target owns yaw when active

    // Consume host aim delta (e.g. host_controls().consume_aim() -> dx, dy in [-1, 1] / pixels):
    // BAMS yaw convention in Spawn: + turns left/CCW, - turns right/CW, 0x10000 == 360 deg.
    // Scale dx so full sweep feels responsive (~0x0600..0x0C00 BAMS at max stick deflection).
    // const auto aim = host_controls().consume_aim();
    // std::int32_t delta_bams = static_cast<std::int32_t>(-aim.x * kYawScaleBams);
    // std::uint32_t yaw = (m.read32(p1 + 0x0070) + delta_bams) & 0xFFFFu;
    // m.write32(p1 + 0x0070, yaw);
    // m.write32(p1 + 0x01D0, yaw);
    // g_pitch_bias_y = std::clamp(g_pitch_bias_y + aim.y * kPitchScale, -40.0f, 40.0f);
}

DC_HOOK_ENTRY(camera_smooth_and_angles) {
    // r4 points to cam->target_pos (cam + 0x0114); only adjust P1's viewport (vp 0).
    if (c.r[4] == kCamVp0PosAddr && is_gameplay_active(m) && g_pitch_bias_y != 0.0f) {
        // c.r[4] + 0x04 = cam->target_pos.y, c.r[4] + 0x34 = cam->target_lookat.y
        dreamcomp::write_f32(m, c.r[4] + 0x04u, dreamcomp::read_f32(m, c.r[4] + 0x04u) - g_pitch_bias_y);
        dreamcomp::write_f32(m, c.r[4] + 0x34u, dreamcomp::read_f32(m, c.r[4] + 0x34u) + g_pitch_bias_y);
    }
    return false;
}
```

> **Implementation note for `player_move_turn_tick`:** Because `0x8C5A2460` may modify `r4` during execution before `rts`, hook `"0x8C5A2460" = "player_move_turn_tick"` (both `@entry` and `@exit`), or resolve P1 via `GameMgr + 0x04` and guard on `(c.r[4] == p1)` captured at `@entry` so the aim delta applies once per frame strictly for P1's entity (preventing 8x multiplication if AI entities run `0x8C5A2460` too).

---

## 5. Phase 04 Verification Plan (Wave 5)

1. Enable `independent_aim = true` in `PortInfo`, add `player_move_turn_tick` + `camera_smooth_and_angles` hooks to `game/spawn.toml` and `src/spawn.cpp`, and build (`cmake --build build`).
2. Verify in-game on a live Battle Royal stage (with `GGAM.BIN` loaded):
   - Mouse/Right-Stick X sweeps smoothly rotate Spawn and orbit the Mode `0` camera (`0x8C59AB0C`) through 360° without jitter or snapping back.
   - Pausing (`Start` / `0x0CFE21E3 == 2`), cutscenes (`*(GameMgr + 0x44) != 0`), and menus (`0x0CFE016F == 4`) do not accumulate drift or spin the entity.
   - Engaging Lock-On (`entity + 0x00D8 != 0` / Mode `1` `0x8C59AF60`) yields gracefully to target lock without fighting `0x8C5987D2`.
   - 2P–4P split-screen / CPU opponents (`entity + 0x00B2 != 0` or AI flags set) remain unaffected by P1's mouse/right-stick delta.
