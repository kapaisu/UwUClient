#pragma once

#include <atomic>
#include <cstdint>

namespace lit::features {

struct Aimbot {
    std::atomic<bool>  enabled{false};
    std::atomic<bool>  sticky{false};
    std::atomic<bool>  team_check{true};
    std::atomic<bool>  draw_fov{false};

    std::atomic<bool>  aim_at_center{true};

    std::atomic<int>   aim_key{0x02};
    std::atomic<int>   hitbox{0};
    std::atomic<float> fov{120.f};

    std::atomic<float> smoothing{4.f};
    std::atomic<float> sensitivity{2.f};
    std::atomic<float> prediction{0.f};
    std::atomic<float> max_distance{2000.f};
};

struct SilentAim {
    std::atomic<bool>  enabled{false};
    std::atomic<bool>  always_on{false};
    std::atomic<bool>  team_check{true};
    std::atomic<bool>  visualizer{false};
    std::atomic<bool>  aim_at_center{true};
    std::atomic<int>   key{0x05};
    std::atomic<int>   hitbox{0};
    std::atomic<float> fov{150.f};
    std::atomic<float> prediction{0.f};
    std::atomic<float> max_distance{2000.f};
};

struct Esp {
    std::atomic<bool> enabled{false};
    std::atomic<bool> boxes{true};
    std::atomic<bool> corner_box{false};
    std::atomic<bool> chams_enabled{false};
    std::atomic<int>  chams_style{0};
    std::atomic<float> chams_alpha{0.85f};
    std::atomic<bool> glow{false};
    std::atomic<bool> rainbow{false};
    std::atomic<bool> color_by_team{false};
    std::atomic<uint32_t> color{0xFFFFFFFFu};
    std::atomic<bool> health{true};
    std::atomic<bool> names{true};
    std::atomic<bool> weapon{true};
    std::atomic<bool> distance{true};
    std::atomic<bool> tracers{false};
    std::atomic<bool> skeleton{false};
    std::atomic<bool> head_dot{false};
    std::atomic<bool> offscreen_arrows{false};
    std::atomic<bool> team_check{true};
    std::atomic<bool> fade_by_distance{true};
    std::atomic<float> max_distance{2500.f};
};

struct Movement {
    std::atomic<bool>  fly{false};
    std::atomic<bool>  noclip{false};
    std::atomic<bool>  infinite_jump{false};
    std::atomic<float> walk_speed{16.f};
    std::atomic<float> jump_power{50.f};
    std::atomic<float> fly_speed{60.f};

    std::atomic<bool>  click_teleport{false};
    std::atomic<int>   click_teleport_key{0x04};
};

struct World {
    std::atomic<bool>  fog_enabled{false};
    std::atomic<uint32_t> fog_color{0xFF808080u};
    std::atomic<float> fog_start{0.f};
    std::atomic<float> fog_end{1000.f};

    std::atomic<bool>  time_enabled{false};
    std::atomic<float> clock_time{14.f};

    std::atomic<bool>  brightness_enabled{false};
    std::atomic<float> brightness{2.f};

    std::atomic<bool>  ambient_enabled{false};
    std::atomic<uint32_t> ambient_color{0xFF000000u};

    std::atomic<bool>  outdoor_ambient_enabled{false};
    std::atomic<uint32_t> outdoor_ambient_color{0xFF808080u};

    std::atomic<bool>  shadows_disabled{false};

    std::atomic<bool>  sky_enabled{false};
    std::atomic<float> star_count{3000.f};
    std::atomic<float> sun_angular_size{21.f};
    std::atomic<float> moon_angular_size{11.f};

    std::atomic<bool>  sky_orientation_enabled{false};
    std::atomic<float> sky_orientation_x{0.f};
    std::atomic<float> sky_orientation_y{0.f};
    std::atomic<float> sky_orientation_z{0.f};

    std::atomic<bool>  exposure_enabled{false};
    std::atomic<float> exposure_compensation{0.f};

    std::atomic<bool>  env_scale_enabled{false};
    std::atomic<float> env_diffuse_scale{0.f};
    std::atomic<float> env_specular_scale{0.f};

    std::atomic<bool>  color_shift_enabled{false};
    std::atomic<uint32_t> color_shift_top{0xFF000000u};
    std::atomic<uint32_t> color_shift_bottom{0xFF000000u};

    std::atomic<bool>  latitude_enabled{false};
    std::atomic<float> geographic_latitude{41.73f};

    std::atomic<bool>  atmosphere_enabled{false};
    std::atomic<float> atmosphere_density{0.f};
    std::atomic<float> atmosphere_offset{0.f};
    std::atomic<float> atmosphere_decay{0.f};
    std::atomic<float> atmosphere_glare{0.f};
    std::atomic<float> atmosphere_haze{0.f};
    std::atomic<uint32_t> atmosphere_color{0xFFFFFFFFu};

    std::atomic<bool>  terrain_water_enabled{false};
    std::atomic<uint32_t> terrain_water_color{0xFF3A6EA5u};
    std::atomic<float> terrain_water_transparency{0.6f};
    std::atomic<float> terrain_water_reflectance{0.1f};
    std::atomic<float> terrain_water_wave_size{0.15f};
    std::atomic<float> terrain_water_wave_speed{20.f};

    std::atomic<bool>  terrain_grass_enabled{false};
    std::atomic<float> terrain_grass_length{0.2f};
};

struct Misc {
    std::atomic<bool> anti_afk{false};
    std::atomic<bool> fullbright{false};
    std::atomic<bool> capture_proof{false};
    std::atomic<int>  panic_key{0x23};
};

struct All {
    Aimbot aimbot;
    SilentAim silent_aim;
    Esp esp;
    Movement movement;
    World world;
    Misc misc;
};

All& settings();

}
