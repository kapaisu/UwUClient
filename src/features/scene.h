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
    float width = 0.f;

    // full oriented size + rotation, for drawing the part's actual projected
    // box outline instead of a bone-to-bone capsule guess - rot is row-major
    // 3x3 (right/up/back basis vectors), identity when not populated
    float size_x = 0.f, size_y = 0.f, size_z = 0.f;
    float rot[9] = { 1,0,0, 0,1,0, 0,0,1 };

    bool  valid = false;
};

struct Entity {
    float       x, y, z;
    float       aim_x, aim_y, aim_z;
    float       silent_aim_x, silent_aim_y, silent_aim_z;
    float       vx, vy, vz;
    float       health;
    float       max_health;
    uintptr_t   player;
    uintptr_t   team;
    std::string name;
    std::string weapon;

    int  rig_type = 0;
    Bone head;
    Bone torso;
    Bone upper_torso, lower_torso;
    Bone l_arm, r_arm, l_leg, r_leg;
    Bone l_up_arm, l_hand, r_up_arm, r_hand;
    Bone l_up_leg, l_foot, r_up_leg, r_foot;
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
