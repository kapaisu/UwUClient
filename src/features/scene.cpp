#include "scene.h"
#include "settings.h"
#include "../roblox/roblox.h"
#include "../roblox/offsets.h"
#include "../roblox/instance.h"
#include "../core/memory.h"

#include <algorithm>
#include <unordered_map>

namespace lit::features {

SceneSnapshot& scene() {
    static SceneSnapshot s;
    return s;
}

SceneDiag& scene_diag() {
    static SceneDiag d;
    return d;
}

void SceneSnapshot::write(std::vector<Entity>&& e, const Camera& c) {
    std::lock_guard lk(m_);
    entities_ = std::move(e);
    camera_ = c;
}

void SceneSnapshot::read(std::vector<Entity>& out_entities, Camera& out_camera) const {
    std::lock_guard lk(m_);
    out_entities = entities_;
    out_camera = camera_;
}

namespace {

std::unordered_map<std::string, uintptr_t> named_children(uintptr_t inst) {
    std::unordered_map<std::string, uintptr_t> out;
    for (auto c : roblox::instance::children(inst)) {
        auto n = roblox::instance::name(c);
        if (!n.empty()) out.emplace(std::move(n), c);
    }
    return out;
}

uintptr_t find(const std::unordered_map<std::string, uintptr_t>& parts, std::string_view name) {
    auto it = parts.find(std::string(name));
    return it == parts.end() ? 0 : it->second;
}

bool read_part_pos(uintptr_t part, float& x, float& y, float& z, float& vx, float& vy, float& vz) {
    if (!part) return false;
    const uint32_t o_prim = roblox::offsets::get("BasePart", "Primitive");
    const uint32_t o_pos  = roblox::offsets::get("Primitive", "Position");
    const uint32_t o_vel  = roblox::offsets::get("Primitive", "AssemblyLinearVelocity");
    if (!o_prim || !o_pos) return false;
    const uintptr_t prim = memory::read<uintptr_t>(roblox::ctx().proc, part + o_prim);
    if (!prim) return false;
    float p[3]{};
    if (!memory::read_raw(roblox::ctx().proc, prim + o_pos, p, sizeof(p))) return false;
    x = p[0]; y = p[1]; z = p[2];
    if (o_vel) {
        float v[3]{};
        if (memory::read_raw(roblox::ctx().proc, prim + o_vel, v, sizeof(v))) {
            vx = v[0]; vy = v[1]; vz = v[2];
        }
    }
    return true;
}

// Size and Rotation both live on the Primitive, same indirection as Position
// above - BasePart has no Size/Rotation fields of its own. Pulling the real
// oriented box (not just a width scalar) is what lets esp.cpp draw each
// part's actual projected outline instead of a bone-to-bone capsule guess.
bool read_part_box(uintptr_t part, float size[3], float rot[9]) {
    if (!part) return false;
    const uint32_t o_prim = roblox::offsets::get("BasePart", "Primitive");
    const uint32_t o_size = roblox::offsets::get("Primitive", "Size");
    const uint32_t o_rot  = roblox::offsets::get("Primitive", "Rotation");
    if (!o_prim || !o_size) return false;
    const uintptr_t prim = memory::read<uintptr_t>(roblox::ctx().proc, part + o_prim);
    if (!prim) return false;
    if (!memory::read_raw(roblox::ctx().proc, prim + o_size, size, 12)) return false;
    if (o_rot) memory::read_raw(roblox::ctx().proc, prim + o_rot, rot, 36);
    return true;
}

Bone read_bone(const std::unordered_map<std::string, uintptr_t>& parts, std::string_view name) {
    Bone b;
    float vx, vy, vz;
    const uintptr_t part = find(parts, name);
    b.valid = read_part_pos(part, b.x, b.y, b.z, vx, vy, vz);
    if (b.valid) {
        float size[3]{};
        if (read_part_box(part, size, b.rot)) {
            b.size_x = size[0]; b.size_y = size[1]; b.size_z = size[2];
            b.width = (size[0] + size[2]) * 0.5f;
        }
    }
    return b;
}

bool read_part(const std::unordered_map<std::string, uintptr_t>& parts, std::string_view part_name,
               float& x, float& y, float& z,
               float& vx, float& vy, float& vz)
{
    return read_part_pos(find(parts, part_name), x, y, z, vx, vy, vz);
}

bool read_root_position(const std::unordered_map<std::string, uintptr_t>& parts, float& x, float& y, float& z) {
    float vx, vy, vz;
    return read_part(parts, "HumanoidRootPart", x, y, z, vx, vy, vz)
        || read_part(parts, "Torso",           x, y, z, vx, vy, vz)
        || read_part(parts, "UpperTorso",      x, y, z, vx, vy, vz);
}

bool read_aim_part(const std::unordered_map<std::string, uintptr_t>& parts, int hitbox,
                   float& x, float& y, float& z,
                   float& vx, float& vy, float& vz)
{
    vx = vy = vz = 0.f;
    switch (hitbox) {
        case 0:
            if (read_part(parts, "Head", x, y, z, vx, vy, vz)) return true;
            break;
        case 1:
            if (read_part(parts, "Head", x, y, z, vx, vy, vz)) { y -= 0.5f; return true; }
            break;
        case 2:
            if (read_part(parts, "UpperTorso", x, y, z, vx, vy, vz)) return true;
            if (read_part(parts, "Torso",      x, y, z, vx, vy, vz)) return true;
            break;
        case 3:
            if (read_part(parts, "LowerTorso", x, y, z, vx, vy, vz)) return true;
            if (read_part(parts, "Torso",      x, y, z, vx, vy, vz)) { y -= 1.0f; return true; }
            break;
        default: break;
    }

    return read_part(parts, "HumanoidRootPart", x, y, z, vx, vy, vz)
        || read_part(parts, "Torso",           x, y, z, vx, vy, vz)
        || read_part(parts, "UpperTorso",      x, y, z, vx, vy, vz);
}

bool read_humanoid(const std::unordered_map<std::string, uintptr_t>& parts, uintptr_t character,
                   float& health, float& max_health, int& rig_type) {
    uintptr_t hum = find(parts, "Humanoid");
    if (!hum && character) hum = roblox::instance::find_child_by_class(character, "Humanoid");
    if (!hum) return false;
    const uint32_t o_h  = roblox::offsets::get("Humanoid", "Health");
    const uint32_t o_mh = roblox::offsets::get("Humanoid", "MaxHealth");
    const uint32_t o_rt = roblox::offsets::get("Humanoid", "RigType");
    if (!o_h || !o_mh) return false;
    health     = memory::read<float>(roblox::ctx().proc, hum + o_h);
    max_health = memory::read<float>(roblox::ctx().proc, hum + o_mh);
    rig_type   = o_rt ? memory::read<int>(roblox::ctx().proc, hum + o_rt) : 0;
    return true;
}

void read_camera(Camera& out) {
    const auto& c = roblox::ctx();
    if (!c.proc.h) return;

    const uint32_t o_visual = roblox::offsets::get("VisualEngine", "Pointer");
    const uint32_t o_vm     = roblox::offsets::get("VisualEngine", "ViewMatrix");
    const uint32_t o_dim    = roblox::offsets::get("VisualEngine", "Dimensions");
    if (!o_visual) return;
    const uintptr_t visual = memory::read<uintptr_t>(c.proc, c.proc.base + o_visual);
    if (!visual) return;

    if (o_vm) memory::read_raw(c.proc, visual + o_vm, out.vp.data(), sizeof(out.vp));
    if (o_dim) {
        float dim[2]{};
        if (memory::read_raw(c.proc, visual + o_dim, dim, sizeof(dim))) {
            out.width  = dim[0];
            out.height = dim[1];
        }
    }

    if (out.width <= 0.f || out.height <= 0.f) {
        const uint32_t o_vp = roblox::offsets::get("Camera", "ViewportSize");
        if (c.camera && o_vp) {
            float vp[2]{};
            if (memory::read_raw(c.proc, c.camera + o_vp, vp, sizeof(vp))) {
                out.width  = vp[0];
                out.height = vp[1];
            }
        }
    }

    const uint32_t o_pos = roblox::offsets::get("Camera", "Position");
    if (c.camera && o_pos) {
        float p[3]{};
        if (memory::read_raw(c.proc, c.camera + o_pos, p, sizeof(p))) {
            out.cam_x = p[0]; out.cam_y = p[1]; out.cam_z = p[2];
        }
    }
}

}

void refresh_scene() {

    const bool esp_on    = settings().esp.enabled.load();
    const bool aim_on    = settings().aimbot.enabled.load();
    const bool silent_on = settings().silent_aim.enabled.load();
    if (!esp_on && !aim_on && !silent_on) {
        scene().write({}, Camera{});
        return;
    }
    if (!roblox::ctx().ready.load() || !roblox::ctx().players) return;

    auto& diag = scene_diag();
    diag.raw_children = 0;
    diag.skipped_local = 0;
    diag.no_model = 0;
    diag.no_root = 0;
    diag.added = 0;

    const uint32_t o_model = roblox::offsets::get("Player", "ModelInstance");
    const uint32_t o_team  = roblox::offsets::get("Player", "Team");
    if (!o_model) return;

    const uintptr_t local = roblox::ctx().local_player;
    const uintptr_t local_team = (local && o_team)
        ? memory::read<uintptr_t>(roblox::ctx().proc, local + o_team)
        : 0;

    const int aim_hitbox    = settings().aimbot.hitbox.load();
    const int silent_hitbox = settings().silent_aim.hitbox.load();

    Camera cam{};
    read_camera(cam);
    cam.local_team = local_team;

    std::vector<Entity> ents;
    const auto players = roblox::instance::children(roblox::ctx().players, 256);
    diag.raw_children = (uint32_t)players.size();
    for (uintptr_t player : players) {
        if (player == local) { ++diag.skipped_local; continue; }

        const uintptr_t character = memory::read<uintptr_t>(
            roblox::ctx().proc, player + o_model);
        if (!character) { ++diag.no_model; continue; }

        const auto parts = named_children(character);

        Entity e{};
        e.player = player;
        e.team = (o_team ? memory::read<uintptr_t>(roblox::ctx().proc, player + o_team) : 0);

        if (!read_root_position(parts, e.x, e.y, e.z)) { ++diag.no_root; continue; }
        if (!read_aim_part(parts, aim_hitbox,
                           e.aim_x, e.aim_y, e.aim_z,
                           e.vx, e.vy, e.vz)) {
            e.aim_x = e.x; e.aim_y = e.y; e.aim_z = e.z;
        }
        {
            float svx, svy, svz;
            if (!read_aim_part(parts, silent_hitbox,
                               e.silent_aim_x, e.silent_aim_y, e.silent_aim_z,
                               svx, svy, svz)) {
                e.silent_aim_x = e.x; e.silent_aim_y = e.y; e.silent_aim_z = e.z;
            }
        }
        read_humanoid(parts, character, e.health, e.max_health, e.rig_type);
        if (e.max_health <= 0.f) { e.health = 0.f; e.max_health = 100.f; }
        e.name = roblox::instance::name(player);

        if (const uintptr_t tool = roblox::instance::find_child_by_class(character, "Tool"))
            e.weapon = roblox::instance::name(tool);

        e.head = read_bone(parts, "Head");
        if (e.rig_type == 1) {
            e.upper_torso = read_bone(parts, "UpperTorso");
            e.lower_torso = read_bone(parts, "LowerTorso");
            e.l_up_arm    = read_bone(parts, "LeftUpperArm");
            e.r_up_arm    = read_bone(parts, "RightUpperArm");
            e.l_hand      = read_bone(parts, "LeftHand");
            e.r_hand      = read_bone(parts, "RightHand");
            e.l_up_leg    = read_bone(parts, "LeftUpperLeg");
            e.r_up_leg    = read_bone(parts, "RightUpperLeg");
            e.l_foot      = read_bone(parts, "LeftFoot");
            e.r_foot      = read_bone(parts, "RightFoot");
        } else {
            e.torso = read_bone(parts, "Torso");
            e.l_arm = read_bone(parts, "Left Arm");
            e.r_arm = read_bone(parts, "Right Arm");
            e.l_leg = read_bone(parts, "Left Leg");
            e.r_leg = read_bone(parts, "Right Leg");
        }

        ++diag.added;
        ents.emplace_back(std::move(e));
    }
    scene().write(std::move(ents), cam);
}

}
