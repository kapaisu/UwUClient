#include "config.h"
#include "overlay.h"
#include "../features/settings.h"

#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <imgui.h>
#include <nlohmann/json.hpp>

namespace ui::colors { extern ImVec4 main; }

#pragma comment(lib, "shell32.lib")

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace lit::app::config {

namespace {

fs::path root() {
    wchar_t* raw = nullptr;
    if (!SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw)))
        return {};
    fs::path p = raw;
    CoTaskMemFree(raw);
    p /= L"lit";
    std::error_code ec; fs::create_directories(p, ec);
    return p;
}

fs::path autosave_path() {
    fs::path p = root();
    if (p.empty()) return {};
    p /= L"config.json";
    return p;
}

fs::path profiles_dir() {
    fs::path p = root();
    if (p.empty()) return {};
    p /= L"configs";
    std::error_code ec; fs::create_directories(p, ec);
    return p;
}

std::string sanitize(const std::string& name) {
    std::string out;
    out.reserve(name.size());
    for (char c : name) {
        if (isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_')
            out.push_back(c);
    }
    return out;
}

fs::path profile_path(const std::string& name) {
    const std::string clean = sanitize(name);
    if (clean.empty()) return {};
    fs::path p = profiles_dir();
    if (p.empty()) return {};
    p /= fs::path(clean + ".json");
    return p;
}

json build_json() {
    json j;
    j["menu_key"] = overlay::menu_key();
    j["accent"]   = { ui::colors::main.x, ui::colors::main.y,
                      ui::colors::main.z, ui::colors::main.w };

    auto& e = features::settings().esp;
    j["esp"] = {
        {"enabled",      e.enabled     .load()},
        {"boxes",        e.boxes       .load()},
        {"corner_box",   e.corner_box  .load()},
        {"chams_enabled", e.chams_enabled.load()},
        {"chams_style",   e.chams_style  .load()},
        {"chams_alpha",   e.chams_alpha  .load()},
        {"glow",         e.glow        .load()},
        {"rainbow",      e.rainbow     .load()},
        {"color_by_team", e.color_by_team.load()},
        {"color",        e.color       .load()},
        {"health",       e.health      .load()},
        {"names",        e.names       .load()},
        {"weapon",       e.weapon      .load()},
        {"distance",     e.distance    .load()},
        {"tracers",      e.tracers     .load()},
        {"skeleton",     e.skeleton    .load()},
        {"head_dot",     e.head_dot    .load()},
        {"offscreen_arrows", e.offscreen_arrows.load()},
        {"team_check",   e.team_check  .load()},
        {"fade_by_distance", e.fade_by_distance.load()},
        {"max_distance", e.max_distance.load()},
    };
    auto& m = features::settings().movement;
    j["movement"] = {
        {"fly",           m.fly          .load()},
        {"noclip",        m.noclip       .load()},
        {"infinite_jump", m.infinite_jump.load()},
        {"walk_speed",    m.walk_speed   .load()},
        {"jump_power",    m.jump_power   .load()},
        {"fly_speed",     m.fly_speed    .load()},
        {"click_teleport",     m.click_teleport    .load()},
        {"click_teleport_key", m.click_teleport_key.load()},
    };
    auto& w = features::settings().world;
    j["world"] = {
        {"fog_enabled",             w.fog_enabled            .load()},
        {"fog_color",               w.fog_color              .load()},
        {"fog_start",               w.fog_start              .load()},
        {"fog_end",                 w.fog_end                .load()},
        {"time_enabled",            w.time_enabled           .load()},
        {"clock_time",              w.clock_time             .load()},
        {"brightness_enabled",      w.brightness_enabled     .load()},
        {"brightness",              w.brightness             .load()},
        {"ambient_enabled",         w.ambient_enabled        .load()},
        {"ambient_color",           w.ambient_color          .load()},
        {"outdoor_ambient_enabled", w.outdoor_ambient_enabled.load()},
        {"outdoor_ambient_color",   w.outdoor_ambient_color  .load()},
        {"shadows_disabled",        w.shadows_disabled       .load()},
        {"sky_enabled",             w.sky_enabled            .load()},
        {"star_count",              w.star_count             .load()},
        {"sun_angular_size",        w.sun_angular_size       .load()},
        {"moon_angular_size",       w.moon_angular_size      .load()},
        {"sky_orientation_enabled", w.sky_orientation_enabled.load()},
        {"sky_orientation_x",       w.sky_orientation_x      .load()},
        {"sky_orientation_y",       w.sky_orientation_y      .load()},
        {"sky_orientation_z",       w.sky_orientation_z      .load()},
        {"exposure_enabled",        w.exposure_enabled       .load()},
        {"exposure_compensation",   w.exposure_compensation  .load()},
        {"env_scale_enabled",       w.env_scale_enabled      .load()},
        {"env_diffuse_scale",       w.env_diffuse_scale      .load()},
        {"env_specular_scale",      w.env_specular_scale     .load()},
        {"color_shift_enabled",     w.color_shift_enabled    .load()},
        {"color_shift_top",         w.color_shift_top        .load()},
        {"color_shift_bottom",      w.color_shift_bottom     .load()},
        {"latitude_enabled",        w.latitude_enabled       .load()},
        {"geographic_latitude",     w.geographic_latitude    .load()},
        {"atmosphere_enabled",      w.atmosphere_enabled     .load()},
        {"atmosphere_density",      w.atmosphere_density     .load()},
        {"atmosphere_offset",       w.atmosphere_offset      .load()},
        {"atmosphere_decay",        w.atmosphere_decay       .load()},
        {"atmosphere_glare",        w.atmosphere_glare       .load()},
        {"atmosphere_haze",         w.atmosphere_haze        .load()},
        {"atmosphere_color",        w.atmosphere_color       .load()},
        {"terrain_water_enabled",      w.terrain_water_enabled     .load()},
        {"terrain_water_color",        w.terrain_water_color       .load()},
        {"terrain_water_transparency", w.terrain_water_transparency.load()},
        {"terrain_water_reflectance",  w.terrain_water_reflectance .load()},
        {"terrain_water_wave_size",    w.terrain_water_wave_size   .load()},
        {"terrain_water_wave_speed",   w.terrain_water_wave_speed  .load()},
        {"terrain_grass_enabled",      w.terrain_grass_enabled     .load()},
        {"terrain_grass_length",       w.terrain_grass_length      .load()},
    };
    auto& a = features::settings().aimbot;
    j["aimbot"] = {
        {"enabled",      a.enabled     .load()},
        {"sticky",       a.sticky      .load()},
        {"team_check",   a.team_check  .load()},
        {"draw_fov",     a.draw_fov    .load()},
        {"aim_at_center", a.aim_at_center.load()},
        {"aim_key",      a.aim_key     .load()},
        {"hitbox",       a.hitbox      .load()},
        {"fov",          a.fov         .load()},
        {"smoothing",    a.smoothing   .load()},
        {"sensitivity",  a.sensitivity .load()},
        {"prediction",   a.prediction  .load()},
        {"max_distance", a.max_distance.load()},
    };
    auto& sa = features::settings().silent_aim;
    j["silent_aim"] = {
        {"enabled",      sa.enabled     .load()},
        {"always_on",    sa.always_on   .load()},
        {"team_check",   sa.team_check  .load()},
        {"visualizer",   sa.visualizer  .load()},
        {"aim_at_center", sa.aim_at_center.load()},
        {"key",          sa.key         .load()},
        {"hitbox",       sa.hitbox      .load()},
        {"fov",          sa.fov         .load()},
        {"prediction",   sa.prediction  .load()},
        {"max_distance", sa.max_distance.load()},
    };
    auto& c = features::settings().misc;
    j["misc"] = {
        {"anti_afk",      c.anti_afk     .load()},
        {"fullbright",    c.fullbright   .load()},
        {"capture_proof", c.capture_proof.load()},
        {"panic_key",     c.panic_key    .load()},
    };
    return j;
}

void apply_json(const json& j) {
    if (j.contains("menu_key") && j["menu_key"].is_number()) {
        overlay::set_menu_key(j["menu_key"].get<int>());
    }
    if (j.contains("accent") && j["accent"].is_array() && j["accent"].size() == 4) {
        ui::colors::main.x = j["accent"][0].get<float>();
        ui::colors::main.y = j["accent"][1].get<float>();
        ui::colors::main.z = j["accent"][2].get<float>();
        ui::colors::main.w = j["accent"][3].get<float>();
    }
    if (j.contains("esp")) {
        const auto& e = j["esp"];
        auto& s = features::settings().esp;
        if (e.contains("enabled"))      s.enabled     .store(e["enabled"].get<bool>());
        if (e.contains("boxes"))        s.boxes       .store(e["boxes"].get<bool>());
        if (e.contains("corner_box"))   s.corner_box  .store(e["corner_box"].get<bool>());
        if (e.contains("chams_enabled")) s.chams_enabled.store(e["chams_enabled"].get<bool>());
        if (e.contains("chams_style"))   s.chams_style  .store(e["chams_style"].get<int>());
        if (e.contains("chams_alpha"))   s.chams_alpha  .store(e["chams_alpha"].get<float>());
        if (e.contains("glow"))         s.glow        .store(e["glow"].get<bool>());
        if (e.contains("rainbow"))      s.rainbow     .store(e["rainbow"].get<bool>());
        if (e.contains("color_by_team")) s.color_by_team.store(e["color_by_team"].get<bool>());
        if (e.contains("color"))        s.color       .store(e["color"].get<uint32_t>());
        if (e.contains("health"))       s.health      .store(e["health"].get<bool>());
        if (e.contains("names"))        s.names       .store(e["names"].get<bool>());
        if (e.contains("weapon"))       s.weapon      .store(e["weapon"].get<bool>());
        if (e.contains("distance"))     s.distance    .store(e["distance"].get<bool>());
        if (e.contains("tracers"))      s.tracers     .store(e["tracers"].get<bool>());
        if (e.contains("skeleton"))     s.skeleton    .store(e["skeleton"].get<bool>());
        if (e.contains("head_dot"))     s.head_dot    .store(e["head_dot"].get<bool>());
        if (e.contains("offscreen_arrows")) s.offscreen_arrows.store(e["offscreen_arrows"].get<bool>());
        if (e.contains("team_check"))   s.team_check  .store(e["team_check"].get<bool>());
        if (e.contains("fade_by_distance")) s.fade_by_distance.store(e["fade_by_distance"].get<bool>());
        if (e.contains("max_distance")) s.max_distance.store(e["max_distance"].get<float>());
    }
    if (j.contains("movement")) {
        const auto& m = j["movement"];
        auto& s = features::settings().movement;
        if (m.contains("fly"))          s.fly          .store(m["fly"].get<bool>());
        if (m.contains("noclip"))       s.noclip       .store(m["noclip"].get<bool>());
        if (m.contains("infinite_jump"))s.infinite_jump.store(m["infinite_jump"].get<bool>());
        if (m.contains("walk_speed"))   s.walk_speed   .store(m["walk_speed"].get<float>());
        if (m.contains("jump_power"))   s.jump_power   .store(m["jump_power"].get<float>());
        if (m.contains("fly_speed"))    s.fly_speed    .store(m["fly_speed"].get<float>());
        if (m.contains("click_teleport"))     s.click_teleport    .store(m["click_teleport"].get<bool>());
        if (m.contains("click_teleport_key")) s.click_teleport_key.store(m["click_teleport_key"].get<int>());
    }
    if (j.contains("world")) {
        const auto& w = j["world"];
        auto& s = features::settings().world;
        if (w.contains("fog_enabled"))             s.fog_enabled            .store(w["fog_enabled"].get<bool>());
        if (w.contains("fog_color"))               s.fog_color              .store(w["fog_color"].get<uint32_t>());
        if (w.contains("fog_start"))                s.fog_start              .store(w["fog_start"].get<float>());
        if (w.contains("fog_end"))                  s.fog_end                .store(w["fog_end"].get<float>());
        if (w.contains("time_enabled"))             s.time_enabled           .store(w["time_enabled"].get<bool>());
        if (w.contains("clock_time"))               s.clock_time             .store(w["clock_time"].get<float>());
        if (w.contains("brightness_enabled"))       s.brightness_enabled     .store(w["brightness_enabled"].get<bool>());
        if (w.contains("brightness"))               s.brightness             .store(w["brightness"].get<float>());
        if (w.contains("ambient_enabled"))          s.ambient_enabled        .store(w["ambient_enabled"].get<bool>());
        if (w.contains("ambient_color"))            s.ambient_color          .store(w["ambient_color"].get<uint32_t>());
        if (w.contains("outdoor_ambient_enabled"))  s.outdoor_ambient_enabled.store(w["outdoor_ambient_enabled"].get<bool>());
        if (w.contains("outdoor_ambient_color"))    s.outdoor_ambient_color  .store(w["outdoor_ambient_color"].get<uint32_t>());
        if (w.contains("shadows_disabled"))         s.shadows_disabled       .store(w["shadows_disabled"].get<bool>());
        if (w.contains("sky_enabled"))              s.sky_enabled            .store(w["sky_enabled"].get<bool>());
        if (w.contains("star_count"))               s.star_count             .store(w["star_count"].get<float>());
        if (w.contains("sun_angular_size"))         s.sun_angular_size       .store(w["sun_angular_size"].get<float>());
        if (w.contains("moon_angular_size"))        s.moon_angular_size      .store(w["moon_angular_size"].get<float>());
        if (w.contains("sky_orientation_enabled"))  s.sky_orientation_enabled.store(w["sky_orientation_enabled"].get<bool>());
        if (w.contains("sky_orientation_x"))        s.sky_orientation_x      .store(w["sky_orientation_x"].get<float>());
        if (w.contains("sky_orientation_y"))        s.sky_orientation_y      .store(w["sky_orientation_y"].get<float>());
        if (w.contains("sky_orientation_z"))        s.sky_orientation_z      .store(w["sky_orientation_z"].get<float>());
        if (w.contains("exposure_enabled"))         s.exposure_enabled       .store(w["exposure_enabled"].get<bool>());
        if (w.contains("exposure_compensation"))    s.exposure_compensation  .store(w["exposure_compensation"].get<float>());
        if (w.contains("env_scale_enabled"))        s.env_scale_enabled      .store(w["env_scale_enabled"].get<bool>());
        if (w.contains("env_diffuse_scale"))        s.env_diffuse_scale      .store(w["env_diffuse_scale"].get<float>());
        if (w.contains("env_specular_scale"))       s.env_specular_scale     .store(w["env_specular_scale"].get<float>());
        if (w.contains("color_shift_enabled"))      s.color_shift_enabled    .store(w["color_shift_enabled"].get<bool>());
        if (w.contains("color_shift_top"))          s.color_shift_top        .store(w["color_shift_top"].get<uint32_t>());
        if (w.contains("color_shift_bottom"))       s.color_shift_bottom     .store(w["color_shift_bottom"].get<uint32_t>());
        if (w.contains("latitude_enabled"))         s.latitude_enabled       .store(w["latitude_enabled"].get<bool>());
        if (w.contains("geographic_latitude"))      s.geographic_latitude    .store(w["geographic_latitude"].get<float>());
        if (w.contains("atmosphere_enabled"))       s.atmosphere_enabled     .store(w["atmosphere_enabled"].get<bool>());
        if (w.contains("atmosphere_density"))       s.atmosphere_density     .store(w["atmosphere_density"].get<float>());
        if (w.contains("atmosphere_offset"))        s.atmosphere_offset      .store(w["atmosphere_offset"].get<float>());
        if (w.contains("atmosphere_decay"))         s.atmosphere_decay       .store(w["atmosphere_decay"].get<float>());
        if (w.contains("atmosphere_glare"))         s.atmosphere_glare       .store(w["atmosphere_glare"].get<float>());
        if (w.contains("atmosphere_haze"))          s.atmosphere_haze        .store(w["atmosphere_haze"].get<float>());
        if (w.contains("atmosphere_color"))         s.atmosphere_color       .store(w["atmosphere_color"].get<uint32_t>());
        if (w.contains("terrain_water_enabled"))      s.terrain_water_enabled     .store(w["terrain_water_enabled"].get<bool>());
        if (w.contains("terrain_water_color"))        s.terrain_water_color       .store(w["terrain_water_color"].get<uint32_t>());
        if (w.contains("terrain_water_transparency")) s.terrain_water_transparency.store(w["terrain_water_transparency"].get<float>());
        if (w.contains("terrain_water_reflectance"))  s.terrain_water_reflectance .store(w["terrain_water_reflectance"].get<float>());
        if (w.contains("terrain_water_wave_size"))    s.terrain_water_wave_size   .store(w["terrain_water_wave_size"].get<float>());
        if (w.contains("terrain_water_wave_speed"))   s.terrain_water_wave_speed  .store(w["terrain_water_wave_speed"].get<float>());
        if (w.contains("terrain_grass_enabled"))      s.terrain_grass_enabled     .store(w["terrain_grass_enabled"].get<bool>());
        if (w.contains("terrain_grass_length"))       s.terrain_grass_length      .store(w["terrain_grass_length"].get<float>());
    }
    if (j.contains("aimbot")) {
        const auto& a = j["aimbot"];
        auto& s = features::settings().aimbot;
        if (a.contains("enabled"))      s.enabled     .store(a["enabled"].get<bool>());
        if (a.contains("sticky"))       s.sticky      .store(a["sticky"].get<bool>());
        if (a.contains("team_check"))   s.team_check  .store(a["team_check"].get<bool>());
        if (a.contains("draw_fov"))     s.draw_fov    .store(a["draw_fov"].get<bool>());
        if (a.contains("aim_at_center")) s.aim_at_center.store(a["aim_at_center"].get<bool>());
        if (a.contains("aim_key"))      s.aim_key     .store(a["aim_key"].get<int>());
        if (a.contains("hitbox"))       s.hitbox      .store(a["hitbox"].get<int>());
        if (a.contains("fov"))          s.fov         .store(a["fov"].get<float>());
        if (a.contains("smoothing"))    s.smoothing   .store(a["smoothing"].get<float>());
        if (a.contains("sensitivity"))  s.sensitivity .store(a["sensitivity"].get<float>());
        if (a.contains("prediction"))   s.prediction  .store(a["prediction"].get<float>());
        if (a.contains("max_distance")) s.max_distance.store(a["max_distance"].get<float>());
    }
    if (j.contains("silent_aim")) {
        const auto& sa = j["silent_aim"];
        auto& s = features::settings().silent_aim;
        if (sa.contains("enabled"))      s.enabled     .store(sa["enabled"].get<bool>());
        if (sa.contains("always_on"))    s.always_on   .store(sa["always_on"].get<bool>());
        if (sa.contains("team_check"))   s.team_check  .store(sa["team_check"].get<bool>());
        if (sa.contains("visualizer"))   s.visualizer  .store(sa["visualizer"].get<bool>());
        if (sa.contains("aim_at_center")) s.aim_at_center.store(sa["aim_at_center"].get<bool>());
        if (sa.contains("key"))          s.key         .store(sa["key"].get<int>());
        if (sa.contains("hitbox"))       s.hitbox      .store(sa["hitbox"].get<int>());
        if (sa.contains("fov"))          s.fov         .store(sa["fov"].get<float>());
        if (sa.contains("prediction"))   s.prediction  .store(sa["prediction"].get<float>());
        if (sa.contains("max_distance")) s.max_distance.store(sa["max_distance"].get<float>());
    }
    if (j.contains("misc")) {
        const auto& c = j["misc"];
        auto& s = features::settings().misc;
        if (c.contains("anti_afk"))      s.anti_afk     .store(c["anti_afk"].get<bool>());
        if (c.contains("fullbright"))    s.fullbright   .store(c["fullbright"].get<bool>());
        if (c.contains("capture_proof")) s.capture_proof.store(c["capture_proof"].get<bool>());
        if (c.contains("panic_key"))     s.panic_key    .store(c["panic_key"].get<int>());
    }
}

bool write_json(const fs::path& p, const json& j) {
    if (p.empty()) return false;
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f.good()) return false;
    const auto out = j.dump(2);
    f.write(out.data(), (std::streamsize)out.size());
    return true;
}

bool read_json(const fs::path& p, json& out) {
    if (p.empty()) return false;
    std::ifstream f(p, std::ios::binary);
    if (!f.good()) return false;
    std::stringstream ss; ss << f.rdbuf();
    try {
        out = json::parse(ss.str());
        return true;
    } catch (...) {

        return false;
    }
}

}

void load() {
    json j;
    if (read_json(autosave_path(), j)) apply_json(j);
}

void save() {
    write_json(autosave_path(), build_json());
}

std::vector<std::string> list_profiles() {
    std::vector<std::string> out;
    const fs::path dir = profiles_dir();
    if (dir.empty()) return out;
    std::error_code ec;
    for (auto& entry : fs::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != L".json") continue;
        out.push_back(entry.path().stem().string());
    }
    std::sort(out.begin(), out.end());
    return out;
}

bool save_profile(const std::string& name) {
    const fs::path p = profile_path(name);
    return write_json(p, build_json());
}

bool load_profile(const std::string& name) {
    const fs::path p = profile_path(name);
    json j;
    if (!read_json(p, j)) return false;
    apply_json(j);
    save();
    return true;
}

bool delete_profile(const std::string& name) {
    const fs::path p = profile_path(name);
    if (p.empty()) return false;
    std::error_code ec;
    return fs::remove(p, ec);
}

}
