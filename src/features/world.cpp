#include "world.h"
#include "settings.h"
#include "../roblox/roblox.h"
#include "../roblox/offsets.h"
#include "../core/memory.h"

namespace lit::features::world {

namespace {

void unpack_rgb(uint32_t col, float out[3]) {
    out[0] = (col & 0xFF) / 255.f;
    out[1] = ((col >> 8)  & 0xFF) / 255.f;
    out[2] = ((col >> 16) & 0xFF) / 255.f;
}

void write_color(uintptr_t inst, const char* klass, const char* field, uint32_t col) {
    const uint32_t o = roblox::offsets::get(klass, field);
    if (!o || !inst) return;
    float rgb[3]; unpack_rgb(col, rgb);
    memory::write_raw(roblox::ctx().proc, inst + o, rgb, sizeof(rgb));
}

void write_color_u8(uintptr_t inst, const char* klass, const char* field, uint32_t col) {
    const uint32_t o = roblox::offsets::get(klass, field);
    if (!o || !inst) return;
    uint8_t rgb[3] = {
        static_cast<uint8_t>(col & 0xFF),
        static_cast<uint8_t>((col >> 8) & 0xFF),
        static_cast<uint8_t>((col >> 16) & 0xFF),
    };
    memory::write_raw(roblox::ctx().proc, inst + o, rgb, sizeof(rgb));
}

void write_float(uintptr_t inst, const char* klass, const char* field, float v) {
    const uint32_t o = roblox::offsets::get(klass, field);
    if (!o || !inst) return;
    memory::write_raw(roblox::ctx().proc, inst + o, &v, sizeof(v));
}

void write_bool(uintptr_t inst, const char* klass, const char* field, bool v) {
    const uint32_t o = roblox::offsets::get(klass, field);
    if (!o || !inst) return;
    uint8_t b = v ? 1 : 0;
    memory::write_raw(roblox::ctx().proc, inst + o, &b, sizeof(b));
}

void write_vec3(uintptr_t inst, const char* klass, const char* field, float x, float y, float z) {
    const uint32_t o = roblox::offsets::get(klass, field);
    if (!o || !inst) return;
    float v[3] = { x, y, z };
    memory::write_raw(roblox::ctx().proc, inst + o, v, sizeof(v));
}

}

void tick() {
    const auto& s = settings().world;
    const auto& c = roblox::ctx();
    if (!c.ready.load() || !c.lighting) return;

    if (s.fog_enabled.load()) {
        write_color_u8(c.lighting, "Lighting", "FogColor", s.fog_color.load());
        write_float(c.lighting, "Lighting", "FogStart", s.fog_start.load());
        write_float(c.lighting, "Lighting", "FogEnd",   s.fog_end.load());
    }

    if (s.time_enabled.load())
        write_float(c.lighting, "Lighting", "ClockTime", s.clock_time.load());

    if (s.brightness_enabled.load())
        write_float(c.lighting, "Lighting", "Brightness", s.brightness.load());

    if (s.ambient_enabled.load())
        write_color_u8(c.lighting, "Lighting", "Ambient", s.ambient_color.load());

    if (s.outdoor_ambient_enabled.load())
        write_color_u8(c.lighting, "Lighting", "OutdoorAmbient", s.outdoor_ambient_color.load());

    if (s.shadows_disabled.load())
        write_bool(c.lighting, "Lighting", "GlobalShadows", false);

    if (c.sky && s.sky_enabled.load()) {
        write_float(c.sky, "Sky", "StarCount",       s.star_count.load());
        write_float(c.sky, "Sky", "SunAngularSize",  s.sun_angular_size.load());
        write_float(c.sky, "Sky", "MoonAngularSize", s.moon_angular_size.load());
    }

    if (c.sky && s.sky_orientation_enabled.load())
        write_vec3(c.sky, "Sky", "SkyboxOrientation",
                   s.sky_orientation_x.load(), s.sky_orientation_y.load(), s.sky_orientation_z.load());

    if (s.exposure_enabled.load())
        write_float(c.lighting, "Lighting", "ExposureCompensation", s.exposure_compensation.load());

    if (s.env_scale_enabled.load()) {
        write_float(c.lighting, "Lighting", "EnvironmentDiffuseScale",  s.env_diffuse_scale.load());
        write_float(c.lighting, "Lighting", "EnvironmentSpecularScale", s.env_specular_scale.load());
    }

    if (s.color_shift_enabled.load()) {
        write_color(c.lighting, "Lighting", "ColorShift_Top",    s.color_shift_top.load());
        write_color(c.lighting, "Lighting", "ColorShift_Bottom", s.color_shift_bottom.load());
    }

    if (s.latitude_enabled.load())
        write_float(c.lighting, "Lighting", "GeographicLatitude", s.geographic_latitude.load());

    if (c.atmosphere && s.atmosphere_enabled.load()) {
        write_float(c.atmosphere, "Atmosphere", "Density", s.atmosphere_density.load());
        write_float(c.atmosphere, "Atmosphere", "Offset",  s.atmosphere_offset.load());
        write_float(c.atmosphere, "Atmosphere", "Decay",   s.atmosphere_decay.load());
        write_float(c.atmosphere, "Atmosphere", "Glare",   s.atmosphere_glare.load());
        write_float(c.atmosphere, "Atmosphere", "Haze",    s.atmosphere_haze.load());
        write_color(c.atmosphere, "Atmosphere", "Color",   s.atmosphere_color.load());
    }

    if (c.terrain && s.terrain_water_enabled.load()) {
        write_color_u8(c.terrain, "Terrain", "WaterColor",        s.terrain_water_color.load());
        write_float(c.terrain, "Terrain", "WaterTransparency",    s.terrain_water_transparency.load());
        write_float(c.terrain, "Terrain", "WaterReflectance",     s.terrain_water_reflectance.load());
        write_float(c.terrain, "Terrain", "WaterWaveSize",        s.terrain_water_wave_size.load());
        write_float(c.terrain, "Terrain", "WaterWaveSpeed",       s.terrain_water_wave_speed.load());
    }

    if (c.terrain && s.terrain_grass_enabled.load())
        write_float(c.terrain, "Terrain", "GrassLength", s.terrain_grass_length.load());
}

}
