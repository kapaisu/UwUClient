#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace lit::features {

struct Bone {
    float x = 0.f, y = 0.f, z = 0.f;
    float width = 0.f;  // studs, max(Size.X, Size.Z) of the part - 0 if BasePart.Size wasn't
                         // resolvable this build, in which case esp.cpp falls back to a fixed ratio
    bool  valid = false;
};

struct Entity {
    float       x, y, z;
    float       aim_x, aim_y, aim_z;              // regular aimbot's chosen hitbox
    float       silent_aim_x, silent_aim_y, silent_aim_z; // silent aim's own chosen hitbox
    float       vx, vy, vz;
    float       health;
    float       max_health;
    uintptr_t   player;
    uintptr_t   team;
    std::string name;

    // resolved once per refresh from a single children() walk of the character - used for
    // skeleton lines and the head dot. rig_type: 0 = R6, 1 = R15 (mirrors Humanoid.RigType)
    int  rig_type = 0;
    Bone head;
    Bone torso;                           // R6
    Bone upper_torso, lower_torso;        // R15
    Bone l_arm, r_arm, l_leg, r_leg;       // R6
    Bone l_up_arm, l_hand, r_up_arm, r_hand; // R15 arms (upper arm -> hand, skipping elbow)
    Bone l_up_leg, l_foot, r_up_leg, r_foot; // R15 legs (upper leg -> foot, skipping knee)
};

struct Camera {
    std::array<float, 16> vp{};
    float                 width  = 0.f;
    float                 height = 0.f;
    float                 cam_x = 0.f, cam_y = 0.f, cam_z = 0.f;
    uintptr_t             local_team = 0;
};

class SceneSnapshot {
public:
    void write(std::vector<Entity>&& e, const Camera& c);
    void read(std::vector<Entity>& out_entities, Camera& out_camera) const;

private:
    mutable std::mutex   m_;
    std::vector<Entity>  entities_;
    Camera               camera_{};
};

SceneSnapshot& scene();

struct SceneDiag {
    std::atomic<uint32_t> raw_children{0};
    std::atomic<uint32_t> skipped_local{0};
    std::atomic<uint32_t> no_model{0};
    std::atomic<uint32_t> no_root{0};
    std::atomic<uint32_t> added{0};
};
SceneDiag& scene_diag();

void refresh_scene();

}
