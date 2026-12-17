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

}

void tick() {
    const auto& s = settings().world;
    const auto& c = roblox::ctx();
    if (!c.ready.load() || !c.lighting) return;

    if (s.fog_enabled.load()) {
        write_color(c.lighting, "Lighting", "FogColor", s.fog_color.load());
        write_float(c.lighting, "Lighting", "FogStart", s.fog_start.load());
        write_float(c.lighting, "Lighting", "FogEnd",   s.fog_end.load());
    }

    if (s.time_enabled.load())
        write_float(c.lighting, "Lighting", "ClockTime", s.clock_time.load());

    if (s.brightness_enabled.load())
        write_float(c.lighting, "Lighting", "Brightness", s.brightness.load());

    if (s.ambient_enabled.load())
        write_color(c.lighting, "Lighting", "Ambient", s.ambient_color.load());

    if (s.outdoor_ambient_enabled.load())
        write_color(c.lighting, "Lighting", "OutdoorAmbient", s.outdoor_ambient_color.load());

    if (s.shadows_disabled.load())
        write_bool(c.lighting, "Lighting", "GlobalShadows", false);

    if (c.sky && s.sky_enabled.load()) {
        write_float(c.sky, "Sky", "StarCount",       s.star_count.load());
        write_float(c.sky, "Sky", "SunAngularSize",  s.sun_angular_size.load());
        write_float(c.sky, "Sky", "MoonAngularSize", s.moon_angular_size.load());
    }
}

}
