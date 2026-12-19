#define IMGUI_DEFINE_MATH_OPERATORS
#define NOMINMAX
#include "aimbot.h"
#include "scene.h"
#include "settings.h"
#include "../roblox/roblox.h"
#include "../roblox/offsets.h"
#include "../core/memory.h"
#include "../core/log.h"

#include <imgui.h>
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <sstream>
#include <thread>

namespace lit::features::aimbot {

namespace {

std::atomic<uintptr_t> g_locked{0};
std::atomic<uintptr_t> g_silent_locked{0};

// mode 0 (direct Camera.Rotation write) was only ever written once per
// feature-tick (a free-running 4ms thread, not phase-locked to anything),
// while any game with its own scripted camera controller recomputes
// Camera.CFrame every single rendered frame - our write would get stomped
// back before the next tick, which is the "flicks toward them then back"
// symptom. Re-asserting the same already-computed rotation from inside the
// overlay's own draw callback (called once per actual rendered frame, same
// place esp::draw already runs) keeps it winning that race continuously
// instead of once every few frames.
std::mutex g_mode0_mtx;
bool g_mode0_valid = false;
uintptr_t g_mode0_camera = 0;
float g_mode0_look[9]{};

void ensure_mode0_spam_thread();

void publish_mode0_look(uintptr_t camera, const float look[9]) {
    {
        std::lock_guard lk(g_mode0_mtx);
        g_mode0_camera = camera;
        memcpy(g_mode0_look, look, sizeof(g_mode0_look));
        g_mode0_valid = true;
    }
    ensure_mode0_spam_thread();
}

void clear_mode0_look() {
    std::lock_guard lk(g_mode0_mtx);
    g_mode0_valid = false;
}

Diag g_diag;
SilentDiag g_silent_diag;

constexpr auto kLogInterval = std::chrono::milliseconds(250);
std::chrono::steady_clock::time_point g_last_diag_log{};
std::chrono::steady_clock::time_point g_last_silent_log{};
bool g_logged_offsets = false;

const char* stage_name(Stage s) {
    switch (s) {
        case Stage::Disabled:   return "disabled";
        case Stage::KeyWaiting: return "key_waiting";
        case Stage::NoTargets:  return "no_targets";
        case Stage::Locked:     return "locked";
    }
    return "?";
}

const char* silent_stage_name(SilentStage s) {
    switch (s) {
        case SilentStage::Disabled:    return "disabled";
        case SilentStage::KeyWaiting:  return "key_waiting";
        case SilentStage::NoCamera:    return "no_camera";
        case SilentStage::NoTargets:   return "no_targets";
        case SilentStage::WriteFailed: return "write_failed";
        case SilentStage::Locked:      return "locked";
    }
    return "?";
}

void log_offsets_once();

struct AimLogGuard {
    std::chrono::steady_clock::time_point& last;
    explicit AimLogGuard(std::chrono::steady_clock::time_point& l) : last(l) {}
    ~AimLogGuard() {
        const auto now = std::chrono::steady_clock::now();
        if (now - last < kLogInterval) return;
        last = now;
        log_offsets_once();
        const auto& s = settings().aimbot;
        const int key = s.aim_key.load();
        std::ostringstream ss;
        ss << "[aim] stage=" << stage_name(g_diag.stage)
           << " key_down=" << ((key == 0 || (GetAsyncKeyState(key) & 0x8000)) ? 1 : 0)
           << " candidates=" << g_diag.candidates
           << " in_fov=" << g_diag.in_fov
           << " locked=0x" << std::hex << g_diag.locked << std::dec
           << " writes_ok=" << g_diag.writes_ok
           << " writes_fail=" << g_diag.writes_fail
           << " cursor=(" << g_diag.cursor_x << "," << g_diag.cursor_y << ")"
           << " target=(" << g_diag.target_sx << "," << g_diag.target_sy << ")"
           << " scene[raw=" << scene_diag().raw_children.load()
           << " skip_local=" << scene_diag().skipped_local.load()
           << " no_model=" << scene_diag().no_model.load()
           << " no_root=" << scene_diag().no_root.load()
           << " added=" << scene_diag().added.load() << "]"
           << " camera_inst=0x" << std::hex << roblox::ctx().camera << std::dec;
        core::log::line(ss.str());
    }
};

struct SilentLogGuard {
    std::chrono::steady_clock::time_point& last;
    explicit SilentLogGuard(std::chrono::steady_clock::time_point& l) : last(l) {}
    ~SilentLogGuard() {
        const auto now = std::chrono::steady_clock::now();
        if (now - last < kLogInterval) return;
        last = now;
        log_offsets_once();
        const auto& s = settings().silent_aim;
        const int key = s.key.load();
        std::ostringstream ss;
        ss << "[silent] stage=" << silent_stage_name(g_silent_diag.stage)
           << " always_on=" << s.always_on.load()
           << " key_down=" << ((s.always_on.load() || key == 0 || (GetAsyncKeyState(key) & 0x8000)) ? 1 : 0)
           << " candidates=" << g_silent_diag.candidates
           << " locked=0x" << std::hex << g_silent_diag.locked << std::dec
           << " writes_ok=" << g_silent_diag.writes_ok
           << " writes_fail=" << g_silent_diag.writes_fail
           << " camera_inst=0x" << std::hex << roblox::ctx().camera << std::dec;
        core::log::line(ss.str());
    }
};

void log_offsets_once() {
    if (g_logged_offsets) return;
    g_logged_offsets = true;
    const auto& st = roblox::offsets::status();
    const char* src = st.source == roblox::offsets::Source::Cache     ? "cache"
                     : st.source == roblox::offsets::Source::Network  ? "network"
                     : st.source == roblox::offsets::Source::LocalDump ? "local_dump"
                     : "none";
    std::ostringstream ss;
    ss << "[offsets] source=" << src << " version=" << st.version
       << " count=" << st.count << " error=" << (st.error.empty() ? "-" : st.error)
       << " Camera.Position=" << roblox::offsets::get("Camera", "Position")
       << " Camera.Rotation=" << roblox::offsets::get("Camera", "Rotation")
       << " Camera.Viewport=" << roblox::offsets::get("Camera", "Viewport")
       << " Camera.ViewportSize=" << roblox::offsets::get("Camera", "ViewportSize")
       << " VisualEngine.Pointer=" << roblox::offsets::get("VisualEngine", "Pointer")
       << " VisualEngine.ViewMatrix=" << roblox::offsets::get("VisualEngine", "ViewMatrix")
       << " VisualEngine.Dimensions=" << roblox::offsets::get("VisualEngine", "Dimensions");
    core::log::line(ss.str());
}

}

const Diag& diag() { return g_diag; }
const SilentDiag& diag_silent() { return g_silent_diag; }

namespace {

bool project(const Camera& c, float x, float y, float z, ImVec2& out) {
    const auto& m = c.vp;
    const float px = m[0]*x + m[1]*y + m[2] *z + m[3];
    const float py = m[4]*x + m[5]*y + m[6] *z + m[7];
    const float pw = m[12]*x + m[13]*y + m[14]*z + m[15];
    if (pw <= 1e-6f) return false;
    const float inv_w = 1.f / pw;
    out.x = (c.width  * 0.5f) * (px * inv_w + 1.f);
    out.y = (c.height * 0.5f) * (1.f - py * inv_w);
    return true;
}

bool get_roblox_cursor(ImVec2& out) {
    POINT p;
    if (!GetCursorPos(&p)) return false;
    HWND rbx = FindWindowW(nullptr, L"Roblox");
    if (rbx && ScreenToClient(rbx, &p)) {
        out.x = (float)p.x;
        out.y = (float)p.y;
        return true;
    }
    out.x = (float)p.x;
    out.y = (float)p.y;
    return true;
}

bool get_aim_reference(const Camera& cam, bool center, ImVec2& out) {
    if (!center && get_roblox_cursor(out)) return true;
    out.x = cam.width  * 0.5f;
    out.y = cam.height * 0.5f;
    return true;
}

void normalize3(float& x, float& y, float& z) {
    const float l = std::sqrt(x*x + y*y + z*z);
    if (l > 1e-6f) { const float inv = 1.f/l; x*=inv; y*=inv; z*=inv; }
}
void cross(float ax, float ay, float az, float bx, float by, float bz,
           float& ox, float& oy, float& oz)
{
    ox = ay*bz - az*by;
    oy = az*bx - ax*bz;
    oz = ax*by - ay*bx;
}

bool write_camera_rotation(uintptr_t camera_inst, float t_pos[3], float blend) {
    const uint32_t o_pos = roblox::offsets::get("Camera", "Position");
    const uint32_t o_rot = roblox::offsets::get("Camera", "Rotation");
    if (!o_pos || !o_rot) return false;

    float cp[3];
    if (!memory::read_raw(roblox::ctx().proc, camera_inst + o_pos, cp, 12))
        return false;

    float fx = t_pos[0] - cp[0], fy = t_pos[1] - cp[1], fz = t_pos[2] - cp[2];
    normalize3(fx, fy, fz);
    float bx = -fx, by = -fy, bz = -fz;

    float rx, ry, rz;
    cross(0.f, 1.f, 0.f, bx, by, bz, rx, ry, rz);
    normalize3(rx, ry, rz);

    float ux, uy, uz;
    cross(bx, by, bz, rx, ry, rz, ux, uy, uz);

    float target[9] = { rx, ux, bx,
                        ry, uy, by,
                        rz, uz, bz };

    float cur[9]{};
    if (blend < 1.f) {
        if (!memory::read_raw(roblox::ctx().proc, camera_inst + o_rot, cur, 36))
            return false;
        for (int i = 0; i < 9; ++i)
            target[i] = cur[i] * (1.f - blend) + target[i] * blend;

        float nr[3] = { target[0], target[3], target[6] }; normalize3(nr[0], nr[1], nr[2]);
        float nu[3] = { target[1], target[4], target[7] };
        float nb[3] = { target[2], target[5], target[8] }; normalize3(nb[0], nb[1], nb[2]);

        cross(nu[0], nu[1], nu[2], nb[0], nb[1], nb[2], nr[0], nr[1], nr[2]);
        normalize3(nr[0], nr[1], nr[2]);
        cross(nb[0], nb[1], nb[2], nr[0], nr[1], nr[2], nu[0], nu[1], nu[2]);
        target[0]=nr[0]; target[3]=nr[1]; target[6]=nr[2];
        target[1]=nu[0]; target[4]=nu[1]; target[7]=nu[2];
        target[2]=nb[0]; target[5]=nb[1]; target[8]=nb[2];
    }

    publish_mode0_look(camera_inst, target);
    return memory::write_raw(roblox::ctx().proc, camera_inst + o_rot, target, 36);
}

bool sync_mode0_once() {
    uintptr_t camera; float look[9];
    {
        std::lock_guard lk(g_mode0_mtx);
        if (!g_mode0_valid) return false;
        camera = g_mode0_camera;
        memcpy(look, g_mode0_look, sizeof(look));
    }
    const uint32_t o_rot = roblox::offsets::get("Camera", "Rotation");
    if (!o_rot || !camera) return false;
    memory::write_raw(roblox::ctx().proc, camera + o_rot, look, 36);
    return true;
}

// Re-stomping once per OUR OWN overlay's rendered frame wasn't enough - our
// overlay is a separate window with its own independent Present/vsync timing,
// not phase-locked to Roblox's internal frame boundary at all. Some frames
// our single write landed before the game's own camera recompute, some
// frames after, which is exactly the on/off flicker: a coin-flip race
// instead of a guaranteed win. A dedicated thread hammering the write as
// fast as the process can manage - instead of once per our frame - shrinks
// the window where the game's own value is ever visible down to near zero,
// since there are now many of our writes landing inside every one of the
// game's own frame intervals instead of exactly one, win-or-lose.
void mode0_spam_thread() {
    for (;;) {
        if (!sync_mode0_once()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
}

void ensure_mode0_spam_thread() {
    static std::once_flag started;
    std::call_once(started, [] {
        std::thread(mode0_spam_thread).detach();
    });
}

struct ViewportShort { int16_t x, y; };

bool read_dimensions(float& w, float& h) {
    const auto& c = roblox::ctx();
    if (!c.proc.h) return false;
    const uint32_t o_visual = roblox::offsets::get("VisualEngine", "Pointer");
    const uint32_t o_dim    = roblox::offsets::get("VisualEngine", "Dimensions");
    if (!o_visual || !o_dim) return false;
    const uintptr_t visual = memory::read<uintptr_t>(c.proc, c.proc.base + o_visual);
    if (!visual) return false;
    float dim[2]{};
    if (!memory::read_raw(c.proc, visual + o_dim, dim, sizeof(dim))) return false;
    w = dim[0]; h = dim[1];
    return w > 0.f && h > 0.f;
}

bool silent_aim_write(float target_sx, float target_sy) {
    const auto& c = roblox::ctx();
    if (!c.camera) return false;
    const uint32_t o_vp = roblox::offsets::get("Camera", "Viewport");
    if (!o_vp) return false;
    float w, h;
    if (!read_dimensions(w, h)) return false;

    ViewportShort vp{
        (int16_t)((w - target_sx) * 2.f),
        (int16_t)((h - target_sy) * 2.f)
    };
    return memory::write_raw(c.proc, c.camera + o_vp, &vp, sizeof(vp));
}

bool silent_aim_reset() {
    const auto& c = roblox::ctx();
    if (!c.camera) return false;
    const uint32_t o_vp = roblox::offsets::get("Camera", "Viewport");
    if (!o_vp) return false;
    float w, h;
    if (!read_dimensions(w, h)) return false;

    ViewportShort vp{ (int16_t)w, (int16_t)h };
    return memory::write_raw(c.proc, c.camera + o_vp, &vp, sizeof(vp));
}

std::chrono::steady_clock::time_point g_last_move{};
constexpr auto kMoveInterval = std::chrono::milliseconds(8);

void move_cursor(float dx, float dy, float sensitivity, float smoothing) {

    const float scale = std::max(0.01f, sensitivity) /
                        std::max(0.01f, smoothing);
    float mx = dx * scale;
    float my = dy * scale;
    if      (mx >  60.f) mx =  60.f;
    else if (mx < -60.f) mx = -60.f;
    if      (my >  60.f) my =  60.f;
    else if (my < -60.f) my = -60.f;
    if ((int)mx == 0 && (int)my == 0) return;
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = (LONG)mx;
    in.mi.dy = (LONG)my;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(in));
}

}

void tick() {
    AimLogGuard _log(g_last_diag_log);
    const auto& s = settings().aimbot;
    if (!s.enabled.load()) { g_locked.store(0); clear_mode0_look(); g_diag.stage = Stage::Disabled; return; }

    const int key = s.aim_key.load();
    if (key != 0 && !(GetAsyncKeyState(key) & 0x8000)) {
        g_locked.store(0);
        clear_mode0_look();
        g_diag.stage = Stage::KeyWaiting;
        return;
    }

    std::vector<Entity> ents;
    Camera cam{};
    scene().read(ents, cam);
    if (ents.empty() || cam.width <= 0.f) {
        clear_mode0_look();
        g_diag.stage = Stage::NoTargets;
        g_diag.candidates = 0;
        g_diag.in_fov     = 0;
        return;
    }

    const bool  team_check = s.team_check.load();
    const bool  sticky     = s.sticky.load();
    const float fov_px     = s.fov.load();
    const float max_d      = s.max_distance.load();
    const float smoothing  = std::max(1.f, s.smoothing.load());
    const float pred_t     = s.prediction.load();
    const float user_sens  = s.sensitivity.load();

    ImVec2 aim_point;
    get_aim_reference(cam, s.aim_at_center.load(), aim_point);
    g_diag.cursor_x = aim_point.x;
    g_diag.cursor_y = aim_point.y;

    const Entity* best = nullptr;
    float best_score = fov_px;
    const uintptr_t locked = sticky ? g_locked.load() : 0;
    uint32_t candidates = 0, in_fov = 0;

    for (const auto& e : ents) {
        if (team_check && cam.local_team && e.team == cam.local_team) continue;

        if (e.max_health > 0.f && e.health <= 0.f && e.max_health != 100.f) continue;

        const float dx = e.x - cam.cam_x;
        const float dy = e.y - cam.cam_y;
        const float dz = e.z - cam.cam_z;
        if (std::sqrt(dx*dx + dy*dy + dz*dz) > max_d) continue;
        ++candidates;

        const float px = e.aim_x + e.vx * pred_t;
        const float py = e.aim_y + e.vy * pred_t;
        const float pz = e.aim_z + e.vz * pred_t;
        ImVec2 sp;
        if (!project(cam, px, py, pz, sp)) continue;

        const float sdx = sp.x - aim_point.x;
        const float sdy = sp.y - aim_point.y;
        const float pd = std::sqrt(sdx*sdx + sdy*sdy);
        if (pd <= fov_px) ++in_fov;

        if (sticky && locked && e.player == locked && pd <= fov_px) {
            best = &e; break;
        }
        if (pd < best_score) { best_score = pd; best = &e; }
    }
    g_diag.candidates = candidates;
    g_diag.in_fov     = in_fov;

    if (!best) {
        g_locked.store(0);
        clear_mode0_look();
        g_diag.stage = Stage::NoTargets;
        return;
    }
    g_locked.store(best->player);
    g_diag.locked = best->player;

    const float px = best->aim_x + best->vx * pred_t;
    const float py = best->aim_y + best->vy * pred_t;
    const float pz = best->aim_z + best->vz * pred_t;
    { ImVec2 tsp; if (project(cam, px, py, pz, tsp)) { g_diag.target_sx = tsp.x; g_diag.target_sy = tsp.y; } }

    ImVec2 sp;
    if (!project(cam, px, py, pz, sp)) return;

    const float sdx = sp.x - aim_point.x;
    const float sdy = sp.y - aim_point.y;
    const float pixel_delta = std::sqrt(sdx*sdx + sdy*sdy);
    if (pixel_delta < 1.f) {
        g_diag.stage = Stage::Locked;
        return;
    }

    float target[3] = { px, py, pz };
    const float blend = 1.f / smoothing;
    const bool ok = write_camera_rotation(roblox::ctx().camera, target, blend > 1.f ? 1.f : blend);

    // the forced write only changes what's rendered - the game's own notion
    // of where the mouse is actually pointing never moves, since no real
    // input happened. Nudging the real cursor toward the target too (same
    // throttle as the write-spam thread) keeps that real state tracking
    // along in the background, so releasing the aim key doesn't snap back
    // to wherever the physical mouse was before the lock started - without
    // this there'd be nothing to "let go of" smoothly.
    const auto now = std::chrono::steady_clock::now();
    if (now - g_last_move >= kMoveInterval) {
        move_cursor(sdx, sdy, user_sens, smoothing);
        g_last_move = now;
    }

    if (ok) ++g_diag.writes_ok; else ++g_diag.writes_fail;
    g_diag.stage = Stage::Locked;
}

void draw(ImDrawList* dl) {
    if (!dl) return;
    const auto& s = settings().aimbot;
    if (!s.enabled.load() || !s.draw_fov.load()) return;

    Camera cam{};
    std::vector<Entity> tmp;
    scene().read(tmp, cam);
    if (cam.width <= 0.f) return;

    ImVec2 aim_point;
    get_aim_reference(cam, s.aim_at_center.load(), aim_point);

    const float radius = s.fov.load();
    if (radius <= 0.f) return;
    dl->AddCircle(aim_point, radius, IM_COL32(0, 0, 0, 180), 96, 2.f);
    dl->AddCircle(aim_point, radius, IM_COL32(255, 255, 255, 220), 96, 1.f);
}

void tick_silent() {
    SilentLogGuard _log(g_last_silent_log);
    const auto& s = settings().silent_aim;
    if (!s.enabled.load()) {
        g_silent_locked.store(0);
        g_silent_diag.stage = SilentStage::Disabled;
        return;
    }

    const int key = s.key.load();
    if (!s.always_on.load() && key != 0 && !(GetAsyncKeyState(key) & 0x8000)) {
        if (g_silent_locked.exchange(0)) silent_aim_reset();
        g_silent_diag.stage = SilentStage::KeyWaiting;
        return;
    }

    if (!roblox::ctx().camera) {
        g_silent_locked.store(0);
        g_silent_diag.stage = SilentStage::NoCamera;
        return;
    }

    std::vector<Entity> ents;
    Camera cam{};
    scene().read(ents, cam);
    if (ents.empty() || cam.width <= 0.f) {
        if (g_silent_locked.exchange(0)) silent_aim_reset();
        g_silent_diag.stage = SilentStage::NoTargets;
        g_silent_diag.candidates = 0;
        return;
    }

    ImVec2 aim_point;
    get_aim_reference(cam, s.aim_at_center.load(), aim_point);

    const bool  team_check = s.team_check.load();
    const float fov_px     = s.fov.load();
    const float max_d      = s.max_distance.load();
    const float pred_t     = s.prediction.load();

    const Entity* best = nullptr;
    float best_score = fov_px;
    uint32_t candidates = 0;

    for (const auto& e : ents) {
        if (team_check && cam.local_team && e.team == cam.local_team) continue;
        if (e.max_health > 0.f && e.health <= 0.f && e.max_health != 100.f) continue;

        const float dx = e.x - cam.cam_x, dy = e.y - cam.cam_y, dz = e.z - cam.cam_z;
        if (std::sqrt(dx*dx + dy*dy + dz*dz) > max_d) continue;
        ++candidates;

        const float px = e.silent_aim_x + e.vx * pred_t;
        const float py = e.silent_aim_y + e.vy * pred_t;
        const float pz = e.silent_aim_z + e.vz * pred_t;
        ImVec2 sp;
        if (!project(cam, px, py, pz, sp)) continue;

        const float sdx = sp.x - aim_point.x, sdy = sp.y - aim_point.y;
        const float pd = std::sqrt(sdx*sdx + sdy*sdy);
        if (pd < best_score) { best_score = pd; best = &e; }
    }
    g_silent_diag.candidates = candidates;

    if (!best) {
        if (g_silent_locked.exchange(0)) silent_aim_reset();
        g_silent_diag.stage = SilentStage::NoTargets;
        return;
    }
    g_silent_locked.store(best->player);
    g_silent_diag.locked = best->player;

    const float px = best->silent_aim_x + best->vx * pred_t;
    const float py = best->silent_aim_y + best->vy * pred_t;
    const float pz = best->silent_aim_z + best->vz * pred_t;
    ImVec2 sp;
    bool wrote = false;
    if (project(cam, px, py, pz, sp)) wrote = silent_aim_write(sp.x, sp.y);

    if (wrote) { ++g_silent_diag.writes_ok;  g_silent_diag.stage = SilentStage::Locked; }
    else       { ++g_silent_diag.writes_fail; g_silent_diag.stage = SilentStage::WriteFailed; }
}

void draw_silent(ImDrawList* dl) {
    if (!dl) return;
    const auto& s = settings().silent_aim;
    if (!s.enabled.load() || !s.visualizer.load()) return;

    const uintptr_t locked = g_silent_locked.load();
    if (!locked) return;

    std::vector<Entity> ents;
    Camera cam{};
    scene().read(ents, cam);
    if (cam.width <= 0.f) return;

    for (const auto& e : ents) {
        if (e.player != locked) continue;
        ImVec2 sp;
        if (project(cam, e.silent_aim_x, e.silent_aim_y, e.silent_aim_z, sp)) {
            dl->AddCircleFilled(sp, 4.f, IM_COL32(0, 0, 0, 210));
            const float pulse = 6.f + (float)std::sin(ImGui::GetTime() * 5.0) * 2.f;
            dl->AddCircle(sp, pulse, IM_COL32(0, 0, 0, 170), 24, 2.f);
        }
        break;
    }
}

}
