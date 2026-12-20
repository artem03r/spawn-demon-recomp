// Spawn: In the Demon's Hand (USA): port registration, widescreen projection patch,
// twin-stick / mouse-aim camera hooks, and HUD rule for dreamcomp.
// Game facts and camera/input analysis: docs/findings/phase-00.md, docs/findings/phase-04-camera.md.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "dream/render/input.h"
#include "dream/runtime/host_ext.h"
#include "dream/runtime/system.h"
#include "dreamcomp/hook.h"
#include "dreamcomp/port.h"
#include "dreamcomp/settings.h"

namespace {

// Verified widescreen projection constants for Spawn: In the Demon's Hand (USA, T1216N V1.000):
// 0x8C017C58 and 0x8C017F20 hold 1.0f / 640.0f (0x3ACCCCCD) in twin viewport setup wrappers
// feeding njSetAspect (0x0C053C00) via 0x0CFE3058. Flycast's 16:9 cheat writes 0x3A99999A.
// Note: 0x8C01A97C also holds 0x3ACCCCCD (fsrra epsilon guard) and must NEVER be patched.
constexpr std::uint32_t kWidescreenAddrs[] = {0x8C017C58u, 0x8C017F20u};
constexpr std::uint32_t kWidescreenBits4x3 = 0x3ACCCCCDu;   // 1.0f / 640.0f (0.0015625f)
constexpr std::uint32_t kWidescreenBits16x9 = 0x3A99999Au;  // 0.001171875f
constexpr float kBaseScale4x3 = 1.0f / 640.0f;
constexpr float kAspect4x3 = 4.0f / 3.0f;
constexpr float kMaxAspect = 32.0f / 9.0f;

// Verified GGAM.BIN / 1ST_READ.BIN camera, entity, and state guard addresses:
constexpr std::uint32_t kGameMgrPtrAddr = 0x0C458004u;
constexpr std::uint32_t kGameMgrCutsceneOff = 0x44u;
constexpr std::uint32_t kCamVp0BaseAddr = 0x0C5FA0DCu;
constexpr std::uint32_t kCamModeOff = 0x000Au;
constexpr std::uint32_t kCamEntityOff = 0x001Cu;
constexpr std::uint32_t kCamTargetPosOff = 0x0114u;
constexpr std::uint32_t kCamCurPosOff = 0x0124u;
constexpr std::uint32_t kCamTargetLookOff = 0x0144u;
constexpr std::uint32_t kCamCurLookOff = 0x0154u;
constexpr std::uint32_t kCamYawOff = 0x0180u;
constexpr std::uint32_t kCamVp0PosAddr = kCamVp0BaseAddr + kCamTargetPosOff;  // cam[0].target_pos

// Live unlock bitfields (1ST_READ.BIN fn_0c013cc0 / fn_0c013ba0) and VMU mirror (SPAWNTDH.SYS).
// Neither fn_0c0139e0 nor fn_0c013a62 copies 0x0CFE01B4/B8 back to 0x0CFF9090/94, so live RAM
// writes remain non-destructive and never alter the player's saved VMU progression.
constexpr std::uint32_t kLiveUnlockLoAddr = 0x0CFE01B4u;
constexpr std::uint32_t kLiveUnlockHiAddr = 0x0CFE01B8u;
constexpr std::uint32_t kVmuUnlockLoAddr = 0x0CFF9090u;
constexpr std::uint32_t kVmuUnlockHiAddr = 0x0CFF9094u;
constexpr std::uint32_t kUnlockLoAllMask = 0x00000FFFu;
constexpr std::uint32_t kUnlockHiAllMask = 0x00FFFFFFu;
constexpr float kBamsToRad = 6.283185307179586f / 65536.0f;
constexpr std::uint32_t kActivePeriphPtrAddr = 0x0C206084u;
constexpr std::uint32_t kStateByteAddr = 0x0CFE016Fu;
constexpr std::uint32_t kFadeLockAddr = 0x0CFE03D0u;
constexpr std::uint32_t kPauseByteAddr = 0x0CFE21E3u;

// PDS_PERIPHERAL offsets (52-byte struct from 1ST_READ.BIN 0x8C0D2748 / 0x8C0242E2).
constexpr std::uint32_t kPeriphIdOff = 0x00u;
constexpr std::uint32_t kPeriphSupportOff = 0x04u;
constexpr std::uint32_t kPeriphX1Off = 0x1Cu;
constexpr std::uint32_t kPeriphY1Off = 0x1Eu;
constexpr std::uint32_t kPeriphSupportX1 = 0x00040000u;
constexpr std::uint32_t kPeriphSupportY1 = 0x00080000u;
constexpr std::int32_t kAnalogDirDeadzone = 40;

constexpr std::uint32_t kEntActiveOff = 0x0000u;
constexpr std::uint32_t kEntYawOff = 0x0070u;
constexpr std::uint32_t kEntPortOff = 0x00B2u;
constexpr std::uint32_t kEntLockTargetOff = 0x00D8u;
constexpr std::uint32_t kEntTargetYawOff = 0x01D0u;
constexpr std::uint32_t kEntAiFlag2Off = 0x01D5u;
constexpr std::uint32_t kEntAiFlag1Off = 0x0691u;
constexpr std::uint32_t kEntWallFlagOff = 0x0722u;
constexpr std::uint8_t kEntWallFlagMode1Bit = 0x04u;
constexpr std::uint32_t kEntInputLockOff = 0x0782u;

struct CameraAimState {
    bool enabled = true;
    bool vertical_camera = false;
    bool invert_y = false;
    float zoom_scale = 1.0f;
    bool unlock_all = false;
    bool unlock_all_applied = false;
    bool synced_mouse_to_stick = false;
    bool last_mouse_to_stick = true;
    std::uint32_t active_p1_entity = 0;
    std::uint32_t active_ttl = 0;
    float pitch_bias_y = 0.0f;
    // Snapshot of unscaled/unbiased target_pos and target_lookat across fn_0c599bca so Mode 1
    // (which carries target_pos over across frames) never compounds zoom or pitch bias.
    bool restore_targets = false;
    std::uint32_t restore_pos_addr = 0;
    float saved_target_pos[3] = {0.0f, 0.0f, 0.0f};
    float saved_target_look[3] = {0.0f, 0.0f, 0.0f};
};

CameraAimState g_cam;

bool is_valid_ram_ptr(std::uint32_t addr) noexcept {
    const std::uint32_t masked = addr & 0x1FFFFFFFu;
    return masked >= 0x0C000000u && masked <= 0x0CFFF000u;
}

bool is_gameplay_active(dream::Memory& m) {
    const std::uint32_t mgr = m.read32(kGameMgrPtrAddr);
    if (!is_valid_ram_ptr(mgr))
        return false;
    if (m.read8(kStateByteAddr) == 4u || m.read8(kFadeLockAddr) != 0u ||
        m.read8(kPauseByteAddr) == 2u) {
        return false;
    }
    const std::uint32_t cs = m.read32(mgr + kGameMgrCutsceneOff);
    return cs == 0u || (is_valid_ram_ptr(cs) && m.read8(cs) == 0u);
}

bool is_human_p1(dream::Memory& m, std::uint32_t entity) {
    if (!is_valid_ram_ptr(entity))
        return false;
    if (m.read8(entity + kEntActiveOff) == 0u)
        return false;
    if (m.read16(entity + kEntPortOff) != 0u)
        return false;
    if (m.read8(entity + kEntAiFlag1Off) != 0u || m.read8(entity + kEntAiFlag2Off) != 0u)
        return false;
    if (m.read8(entity + kEntInputLockOff) != 0u)
        return false;
    return true;
}

void sync_mouse_to_stick(bool enabled) noexcept {
    auto& hc = dream::host::host_controls();
    if (!hc.set_mouse_to_stick)
        return;
    const bool want_stick = !enabled;
    if (!g_cam.synced_mouse_to_stick || g_cam.last_mouse_to_stick != want_stick) {
        hc.set_mouse_to_stick(want_stick);
        g_cam.synced_mouse_to_stick = true;
        g_cam.last_mouse_to_stick = want_stick;
    }
}

void rotate_cam_xz(dream::Memory& m, std::uint32_t pos_addr, std::uint32_t look_addr,
                   float angle_rad) {
    const float lx = dreamcomp::read_f32(m, look_addr + 0x00u);
    const float lz = dreamcomp::read_f32(m, look_addr + 0x08u);
    const float dx = dreamcomp::read_f32(m, pos_addr + 0x00u) - lx;
    const float dz = dreamcomp::read_f32(m, pos_addr + 0x08u) - lz;
    const float c = std::cos(angle_rad);
    const float s = std::sin(angle_rad);
    dreamcomp::write_f32(m, pos_addr + 0x00u, lx + (dx * c - dz * s));
    dreamcomp::write_f32(m, pos_addr + 0x08u, lz + (dx * s + dz * c));
}

std::uint32_t float_bits(float v) noexcept {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof(u));
    return u;
}

void apply_widescreen(dream::System& sys, float aspect) {
    // Track our own previous write so dynamic window resizes and 4:3 toggles still update when
    // the game doesn't recompute 1/640 every frame, while resetting if RAM is repurposed.
    static bool s_wrote = false;
    static std::uint32_t s_last_written_bits = 0;

    const float clamped_aspect = std::clamp(aspect, kAspect4x3, kMaxAspect);
    const float target = kBaseScale4x3 * kAspect4x3 / clamped_aspect;
    const std::uint32_t target_bits = float_bits(target);

    bool wrote_any = false;
    for (const std::uint32_t addr : kWidescreenAddrs) {
        const std::uint32_t cur_bits = sys.memory.read32(addr);
        const bool is_known_scale =
            cur_bits == kWidescreenBits4x3 || cur_bits == kWidescreenBits16x9 ||
            (s_wrote && cur_bits == s_last_written_bits);
        if (!is_known_scale)
            continue;
        if (cur_bits != target_bits)
            dreamcomp::write_f32(sys.memory, addr, target);
        wrote_any = true;
    }
    s_wrote = wrote_any;
    if (wrote_any)
        s_last_written_bits = target_bits;
}

float parse_camera_zoom(const std::string& preset) noexcept {
    if (preset == "close")
        return 0.80f;
    if (preset == "far")
        return 1.25f;
    if (preset == "wide")
        return 1.50f;
    return 1.00f;
}

void scale_cam_from_look(dream::Memory& m, std::uint32_t pos_addr, std::uint32_t look_addr,
                         float scale) {
    if (scale == 1.0f)
        return;
    for (std::uint32_t off : {0x00u, 0x04u, 0x08u}) {
        const float l = dreamcomp::read_f32(m, look_addr + off);
        const float p = dreamcomp::read_f32(m, pos_addr + off);
        dreamcomp::write_f32(m, pos_addr + off, l + (p - l) * scale);
    }
}

void apply_unlock_all(dream::Memory& m) {
    const std::uint32_t vmu_lo = m.read32(kVmuUnlockLoAddr);
    if ((vmu_lo & kUnlockLoAllMask) != kUnlockLoAllMask)
        return;  // VMU/save struct not initialized yet (early boot / CRT0)
    if (g_cam.unlock_all) {
        const std::uint32_t cur_lo = m.read32(kLiveUnlockLoAddr);
        const std::uint32_t cur_hi = m.read32(kLiveUnlockHiAddr);
        const std::uint32_t want_lo = cur_lo | kUnlockLoAllMask;
        const std::uint32_t want_hi = cur_hi | kUnlockHiAllMask;
        if (cur_lo != want_lo)
            m.write32(kLiveUnlockLoAddr, want_lo);
        if (cur_hi != want_hi)
            m.write32(kLiveUnlockHiAddr, want_hi);
        g_cam.unlock_all_applied = true;
    } else if (g_cam.unlock_all_applied) {
        m.write32(kLiveUnlockLoAddr, vmu_lo);
        m.write32(kLiveUnlockHiAddr, m.read32(kVmuUnlockHiAddr));
        g_cam.unlock_all_applied = false;
    }
}

void on_port_start(dream::System&, dreamcomp::Settings& settings) {
    g_cam = CameraAimState{};
    g_cam.enabled = settings.get_bool("twin_stick_camera", true);
    g_cam.vertical_camera = settings.get_bool("vertical_camera", false);
    g_cam.invert_y = settings.get_bool("invert_y", false);
    g_cam.zoom_scale = parse_camera_zoom(settings.get("camera_zoom", "default"));
    g_cam.unlock_all = settings.get_bool("unlock_all_characters", false);
    sync_mouse_to_stick(false);
}

void on_port_vblank(dream::System& sys, dreamcomp::Settings& settings) {
    g_cam.enabled = settings.get_bool("twin_stick_camera", true);
    g_cam.vertical_camera = settings.get_bool("vertical_camera", false);
    if (!g_cam.vertical_camera)
        g_cam.pitch_bias_y = 0.0f;
    g_cam.invert_y = settings.get_bool("invert_y", false);
    g_cam.zoom_scale = parse_camera_zoom(settings.get("camera_zoom", "default"));
    g_cam.unlock_all = settings.get_bool("unlock_all_characters", false);
    apply_unlock_all(sys.memory);
    if (g_cam.active_ttl > 0u) {
        --g_cam.active_ttl;
        if (g_cam.active_ttl == 0u) {
            g_cam.active_p1_entity = 0u;
            g_cam.pitch_bias_y = 0.0f;
        }
    }
    sync_mouse_to_stick(g_cam.enabled && g_cam.active_ttl > 0u);
}

dream::render::DeviceBindings spawn_wasd_mouse_preset() {
    using dream::render::BindSource;
    using dream::render::Binding;
    using dream::render::PadControl;

    dream::render::DeviceBindings d;
    auto key = [](const char* name) { return Binding{BindSource::Key, name, 1}; };
    auto mouse = [](const char* name) { return Binding{BindSource::MouseButton, name, 1}; };

    d[PadControl::StickUp] = key("W");
    d.slot(PadControl::StickUp, 1) = key("Up");
    d[PadControl::StickDown] = key("S");
    d.slot(PadControl::StickDown, 1) = key("Down");
    d[PadControl::StickLeft] = key("A");
    d.slot(PadControl::StickLeft, 1) = key("Left");
    d[PadControl::StickRight] = key("D");
    d.slot(PadControl::StickRight, 1) = key("Right");

    d[PadControl::Up] = key("Up");
    d[PadControl::Down] = key("Down");
    d[PadControl::Left] = key("Left");
    d[PadControl::Right] = key("Right");

    // Spawn Type A defaults (0x0CFF9000):
    //   X (0x0200) = Attack / Fire, A (0x0100) = Jump, B (0x0080) = Item / Sub-weapon,
    //   L / Y (0x0040) = Camera center / Lock-off, R (0x0300) = Jump + Attack shortcut.
    // Every mouse button is assigned to exactly one Dreamcast control so LMB fires without jumping.
    d[PadControl::X] = mouse("left");
    d[PadControl::A] = key("Space");
    d[PadControl::B] = key("Left Shift");
    d[PadControl::Y] = key("Q");
    d[PadControl::LeftTrigger] = mouse("right");
    d[PadControl::RightTrigger] = key("E");
    d.slot(PadControl::RightTrigger, 1) = key("Right Ctrl");
    d[PadControl::Start] = key("Return");
    return d;
}

const dreamcomp::PortInfo kInfo = [] {
    dreamcomp::PortInfo p;
    p.id = "spawn";
    p.title = "Spawn: In the Demon's Hand";
    p.players = 4;
    p.show_mods = false;
    p.independent_aim = true;
    p.vertical_camera_option = true;
    p.camera_zoom = true;
    p.unlock_all_characters = true;
    p.default_fps = "60";
    p.wasd_mouse_preset = &spawn_wasd_mouse_preset;

    p.widescreen = &apply_widescreen;
    p.widescreen_anamorphic = true;
    p.max_aspect = kMaxAspect;

    // Hybrid 3D+2D UI: 3D-projected panels (VITAL/RADAR tray at z ~ 0.052) stay centred by
    // apply_widescreen(), while 2D sprites and flat type-4 UI boxes (POINT scoreboard, ranking
    // bars) sit at z >= 0.066 (world enemy HP bars sit at z ~ 0.033). Keep HUD centred
    // (allow_edges = false), catch lone overlay sprites (overlay_z = 0.06f), and correct flat
    // type-4 polygons only at z >= 0.06f so 3D-projected panels are never double-squeezed.
    p.hud.enabled = true;
    p.hud.min_shared = 2;
    p.hud.overlay_z = 0.06f;
    p.hud.full_width = 600.0f;
    p.hud.polygons = true;
    p.hud.polygon_min_z = 0.06f;
    p.hud.packed_polygons_only = true;
    p.hud.backdrop_cover = 0.6f;
    p.hud.allow_edges = false;

    p.on_start = &on_port_start;
    p.on_vblank = &on_port_vblank;
    return p;
}();

dreamcomp::RegisterPort g_register(kInfo);

}  // namespace

DC_HOOK_EXIT(pad_pack_analog) {
    const std::uint32_t periph = m.read32(kActivePeriphPtrAddr);
    if (!is_valid_ram_ptr(periph) || m.read32(periph + kPeriphIdOff) == 0u)
        return;

    const std::uint32_t support = m.read32(periph + kPeriphSupportOff);
    if ((support & (kPeriphSupportX1 | kPeriphSupportY1)) == 0u)
        return;

    const std::int32_t x1 = (support & kPeriphSupportX1)
                                ? static_cast<std::int16_t>(m.read16(periph + kPeriphX1Off))
                                : 0;
    const std::int32_t y1 = (support & kPeriphSupportY1)
                                ? static_cast<std::int16_t>(m.read16(periph + kPeriphY1Off))
                                : 0;

    std::uint32_t dir_bits = 0u;
    if (y1 < -kAnalogDirDeadzone)
        dir_bits |= 0x2000u;  // Up
    else if (y1 > kAnalogDirDeadzone)
        dir_bits |= 0x1000u;  // Down
    if (x1 < -kAnalogDirDeadzone)
        dir_bits |= 0x0800u;  // Left
    else if (x1 > kAnalogDirDeadzone)
        dir_bits |= 0x0400u;  // Right

    c.r[0] = (c.r[0] & 0xFFFFu) | dir_bits;
}

DC_HOOK_ENTRY(player_move_turn_tick) {
    g_cam.active_p1_entity = 0u;
    if (!g_cam.enabled || !is_gameplay_active(m) || !is_human_p1(m, c.r[4]))
        return false;

    const std::uint32_t p1 = c.r[4];
    g_cam.active_p1_entity = p1;

    const bool was_active = g_cam.active_ttl > 0u;
    g_cam.active_ttl = 2u;
    sync_mouse_to_stick(true);

    auto& hc = dream::host::host_controls();
    if (!hc.consume_aim)
        return false;

    const dream::host::AimInput aim = hc.consume_aim();
    if (!was_active)
        return false;

    float delta_bams = 0.0f;
    float pitch_delta = 0.0f;
    const float sens_norm =
        static_cast<float>(std::clamp(aim.mouse_sensitivity, 1, 100)) / 100.0f;

    if (aim.mouse_aim_active) {
        if (aim.mouse_dx != 0.0f) {
            const float bams_per_px = 10.0f + sens_norm * 80.0f;
            delta_bams -= aim.mouse_dx * bams_per_px;
        }
        if (aim.mouse_dy != 0.0f) {
            const float units_per_px = 0.04f + sens_norm * 0.24f;
            pitch_delta -= aim.mouse_dy * units_per_px;
        }
    }
    if (aim.rstick_x != 0.0f) {
        const float rx = std::clamp(aim.rstick_x, -1.0f, 1.0f);
        const float curved = rx * (0.4f + 0.6f * std::fabs(rx));
        delta_bams -= curved * 520.0f;
    }
    if (aim.rstick_y != 0.0f) {
        const float ry = std::clamp(aim.rstick_y, -1.0f, 1.0f);
        const float curved_y = ry * (0.4f + 0.6f * std::fabs(ry));
        pitch_delta -= curved_y * 1.8f;
    }

    if (delta_bams != 0.0f) {
        const std::int32_t step = static_cast<std::int32_t>(std::lround(delta_bams));
        if (step != 0) {
            if (m.read32(p1 + kEntLockTargetOff) != 0u)
                m.write32(p1 + kEntLockTargetOff, 0u);
            const std::uint32_t new_yaw =
                static_cast<std::uint32_t>(static_cast<std::int32_t>(m.read32(p1 + kEntYawOff)) +
                                           step) &
                0xFFFFu;
            const std::uint32_t new_tyaw =
                static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(m.read32(p1 + kEntTargetYawOff)) + step) &
                0xFFFFu;
            m.write32(p1 + kEntYawOff, new_yaw);
            m.write32(p1 + kEntTargetYawOff, new_tyaw);

            const std::uint32_t new_cyaw =
                static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(m.read32(kCamVp0BaseAddr + kCamYawOff)) - step) &
                0xFFFFu;
            m.write32(kCamVp0BaseAddr + kCamYawOff, new_cyaw);

            const float cam_rot_rad = -static_cast<float>(step) * kBamsToRad;
            rotate_cam_xz(m, kCamVp0BaseAddr + kCamTargetPosOff,
                          kCamVp0BaseAddr + kCamTargetLookOff, cam_rot_rad);
            rotate_cam_xz(m, kCamVp0BaseAddr + kCamCurPosOff,
                          kCamVp0BaseAddr + kCamCurLookOff, cam_rot_rad);
        }
    }
    if (!g_cam.vertical_camera) {
        g_cam.pitch_bias_y = 0.0f;
    } else {
        if (g_cam.invert_y)
            pitch_delta = -pitch_delta;
        if (pitch_delta != 0.0f)
            g_cam.pitch_bias_y = std::clamp(g_cam.pitch_bias_y + pitch_delta, -35.0f, 35.0f);
    }

    return false;
}

DC_HOOK_ENTRY(camera_mode0_wall_clamp) {
    // r4 = table_idx, r5 = Camera*. Scale P1's Mode 0 desired offset around look-at BEFORE
    // fn_0c59a744 wall pull-in and the +105.0f floor clamp run. Guard substate <= 2 so we only
    // scale on paths where fn_0c59ab0c freshly rebuilt target_pos via fn_0c59a280.
    if (g_cam.zoom_scale != 1.0f &&
        (c.r[5] & 0x1FFFFFFFu) == (kCamVp0BaseAddr & 0x1FFFFFFFu) &&
        m.read8(c.r[5] + 0x02u) <= 2u && is_gameplay_active(m)) {
        scale_cam_from_look(m, c.r[5] + kCamTargetPosOff, c.r[5] + kCamTargetLookOff,
                            g_cam.zoom_scale);
    }
    return false;
}

DC_HOOK_ENTRY(camera_smooth_and_angles) {
    g_cam.restore_targets = false;
    if ((c.r[4] & 0x1FFFFFFFu) != (kCamVp0PosAddr & 0x1FFFFFFFu) || !is_gameplay_active(m))
        return false;

    const std::uint32_t pos_addr = c.r[4];
    const std::uint32_t look_addr = pos_addr + (kCamTargetLookOff - kCamTargetPosOff);

    // Mode 1 (lock-on, fn_0c59af60) carries target_pos over across frames rather than rebuilding
    // it from a table like Mode 0. Scaling target_pos without restoring it on exit compounds
    // zoom^N every frame until fn_0c59cf80 / 0x0C59BD3C clamps it and oscillates the view.
    float mode1_scale = 1.0f;
    if (g_cam.zoom_scale != 1.0f && m.read16(kCamVp0BaseAddr + kCamModeOff) == 1u) {
        mode1_scale = g_cam.zoom_scale;
        const std::uint32_t ent = m.read32(kCamVp0BaseAddr + kCamEntityOff);
        if (mode1_scale > 1.0f && is_valid_ram_ptr(ent) &&
            (m.read8(ent + kEntWallFlagOff) & kEntWallFlagMode1Bit) != 0u) {
            mode1_scale = 1.0f;
        }
    }

    const bool apply_pitch =
        g_cam.enabled && g_cam.vertical_camera && g_cam.active_ttl > 0u &&
        g_cam.pitch_bias_y != 0.0f;
    if (mode1_scale == 1.0f && !apply_pitch)
        return false;

    g_cam.restore_targets = true;
    g_cam.restore_pos_addr = pos_addr;
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t off = static_cast<std::uint32_t>(i * 4);
        g_cam.saved_target_pos[i] = dreamcomp::read_f32(m, pos_addr + off);
        g_cam.saved_target_look[i] = dreamcomp::read_f32(m, look_addr + off);
    }

    if (mode1_scale != 1.0f)
        scale_cam_from_look(m, pos_addr, look_addr, mode1_scale);
    if (apply_pitch) {
        dreamcomp::write_f32(m, pos_addr + 0x04u,
                             dreamcomp::read_f32(m, pos_addr + 0x04u) - g_cam.pitch_bias_y);
        dreamcomp::write_f32(m, look_addr + 0x04u,
                             dreamcomp::read_f32(m, look_addr + 0x04u) + g_cam.pitch_bias_y);
    }
    return false;
}

DC_HOOK_EXIT(camera_smooth_and_angles) {
    if (!g_cam.restore_targets)
        return;
    const std::uint32_t pos_addr = g_cam.restore_pos_addr;
    const std::uint32_t look_addr = pos_addr + (kCamTargetLookOff - kCamTargetPosOff);
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t off = static_cast<std::uint32_t>(i * 4);
        dreamcomp::write_f32(m, pos_addr + off, g_cam.saved_target_pos[i]);
        dreamcomp::write_f32(m, look_addr + off, g_cam.saved_target_look[i]);
    }
    g_cam.restore_targets = false;
}
