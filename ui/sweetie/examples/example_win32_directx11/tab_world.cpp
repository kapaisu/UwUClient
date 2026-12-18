#include "gui.h"
#include "gui_colors.h"
#include "../../../../src/features/settings.h"
#include "../../../../src/app/config.h"

static void color_row(const char* checkbox_label, bool& enabled, std::atomic<bool>& enabled_store,
                       const char* color_label, std::atomic<uint32_t>& color_store)
{
    if (ImGui::Checkbox(checkbox_label, &enabled)) { enabled_store.store(enabled); lit::app::config::save(); }

    ImGui::BeginDisabled(!enabled);
    ImVec4 cur = ImGui::ColorConvertU32ToFloat4(color_store.load());
    float col4[4] = { cur.x, cur.y, cur.z, cur.w };
    ImGui::SetNextItemWidth(-1);
    if (ImGui::ColorEdit3(color_label, col4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
        color_store.store(ImGui::ColorConvertFloat4ToU32(ImVec4(col4[0], col4[1], col4[2], 1.f)));
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
    ImGui::EndDisabled();
}

void ui::tabs::world(const TabCategory tab)
{
    if (tab.name != "world") return;

    auto& w = lit::features::settings().world;

    // these are client-side overrides written straight to Lighting/Lighting.Sky every tick -
    // the server never sees them, so nobody else in the game sees your fog/time/sky changes
    if (ui::begin_child_left("fog", 190))
    {
        bool fog_enabled = w.fog_enabled.load();
        color_row("custom fog", fog_enabled, w.fog_enabled, "fog color", w.fog_color);

        float fog_start = w.fog_start.load();
        float fog_end   = w.fog_end.load();
        ImGui::BeginDisabled(!fog_enabled);
        if (ImGui::SliderFloat("fog start", &fog_start, 0.f, 2000.f, "%.0f")) w.fog_start.store(fog_start);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("fog end",   &fog_end,   0.f, 100000.f, "%.0f")) w.fog_end.store(fog_end);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();
    }
    ImGui::EndChild();

    if (ui::begin_child_left("lighting", 190))
    {
        bool time_enabled = w.time_enabled.load();
        if (ImGui::Checkbox("custom time of day", &time_enabled)) { w.time_enabled.store(time_enabled); lit::app::config::save(); }
        float clock = w.clock_time.load();
        ImGui::BeginDisabled(!time_enabled);
        if (ImGui::SliderFloat("clock time", &clock, 0.f, 24.f, "%.1fh")) w.clock_time.store(clock);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        bool bright_enabled = w.brightness_enabled.load();
        if (ImGui::Checkbox("custom brightness", &bright_enabled)) { w.brightness_enabled.store(bright_enabled); lit::app::config::save(); }
        float brightness = w.brightness.load();
        ImGui::BeginDisabled(!bright_enabled);
        if (ImGui::SliderFloat("brightness", &brightness, 0.f, 10.f, "%.1f")) w.brightness.store(brightness);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        bool shadows_off = w.shadows_disabled.load();
        if (ImGui::Checkbox("disable shadows", &shadows_off)) { w.shadows_disabled.store(shadows_off); lit::app::config::save(); }
    }
    ImGui::EndChild();

    if (ui::begin_child_left("lighting extras", 220))
    {
        bool exposure = w.exposure_enabled.load();
        if (ImGui::Checkbox("custom exposure", &exposure)) { w.exposure_enabled.store(exposure); lit::app::config::save(); }
        float exp_v = w.exposure_compensation.load();
        ImGui::BeginDisabled(!exposure);
        if (ImGui::SliderFloat("exposure", &exp_v, -5.f, 5.f, "%.2f")) w.exposure_compensation.store(exp_v);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        bool env_scale = w.env_scale_enabled.load();
        if (ImGui::Checkbox("custom reflections", &env_scale)) { w.env_scale_enabled.store(env_scale); lit::app::config::save(); }
        float diff = w.env_diffuse_scale.load();
        float spec = w.env_specular_scale.load();
        ImGui::BeginDisabled(!env_scale);
        if (ImGui::SliderFloat("diffuse scale",  &diff, 0.f, 1.f, "%.2f")) w.env_diffuse_scale.store(diff);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("specular scale", &spec, 0.f, 1.f, "%.2f")) w.env_specular_scale.store(spec);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        bool lat_enabled = w.latitude_enabled.load();
        if (ImGui::Checkbox("custom sun/moon latitude", &lat_enabled)) { w.latitude_enabled.store(lat_enabled); lit::app::config::save(); }
        float lat = w.geographic_latitude.load();
        ImGui::BeginDisabled(!lat_enabled);
        if (ImGui::SliderFloat("latitude", &lat, -90.f, 90.f, "%.1f")) w.geographic_latitude.store(lat);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();
    }
    ImGui::EndChild();

    if (ui::begin_child_left("color grading", 150))
    {
        bool shift = w.color_shift_enabled.load();
        if (ImGui::Checkbox("custom color shift", &shift)) { w.color_shift_enabled.store(shift); lit::app::config::save(); }

        ImGui::BeginDisabled(!shift);
        ImVec4 top = ImGui::ColorConvertU32ToFloat4(w.color_shift_top.load());
        float top4[4] = { top.x, top.y, top.z, top.w };
        ImGui::SetNextItemWidth(-1);
        if (ImGui::ColorEdit3("top",    top4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
            w.color_shift_top.store(ImGui::ColorConvertFloat4ToU32(ImVec4(top4[0], top4[1], top4[2], 1.f)));
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        ImVec4 bot = ImGui::ColorConvertU32ToFloat4(w.color_shift_bottom.load());
        float bot4[4] = { bot.x, bot.y, bot.z, bot.w };
        ImGui::SetNextItemWidth(-1);
        if (ImGui::ColorEdit3("bottom", bot4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
            w.color_shift_bottom.store(ImGui::ColorConvertFloat4ToU32(ImVec4(bot4[0], bot4[1], bot4[2], 1.f)));
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();
    }
    ImGui::EndChild();

    if (ui::begin_child_right("ambient", 190))
    {
        bool amb = w.ambient_enabled.load();
        color_row("custom ambient", amb, w.ambient_enabled, "ambient color", w.ambient_color);

        bool oamb = w.outdoor_ambient_enabled.load();
        color_row("custom outdoor ambient", oamb, w.outdoor_ambient_enabled, "outdoor ambient color", w.outdoor_ambient_color);
    }
    ImGui::EndChild();

    if (ui::begin_child_right("sky", 230))
    {
        bool sky_enabled = w.sky_enabled.load();
        if (ImGui::Checkbox("custom sky", &sky_enabled)) { w.sky_enabled.store(sky_enabled); lit::app::config::save(); }

        float stars = w.star_count.load();
        float sun   = w.sun_angular_size.load();
        float moon  = w.moon_angular_size.load();

        ImGui::BeginDisabled(!sky_enabled);
        if (ImGui::SliderFloat("star count", &stars, 0.f, 10000.f, "%.0f")) w.star_count.store(stars);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("sun size",   &sun,   0.f, 50.f,    "%.1f")) w.sun_angular_size.store(sun);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("moon size",  &moon,  0.f, 50.f,    "%.1f")) w.moon_angular_size.store(moon);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        ImGui::Spacing();
        bool orient = w.sky_orientation_enabled.load();
        if (ImGui::Checkbox("rotate skybox", &orient)) { w.sky_orientation_enabled.store(orient); lit::app::config::save(); }
        float ox = w.sky_orientation_x.load();
        float oy = w.sky_orientation_y.load();
        float oz = w.sky_orientation_z.load();
        ImGui::BeginDisabled(!orient);
        if (ImGui::SliderFloat("pitch", &ox, -180.f, 180.f, "%.0f")) w.sky_orientation_x.store(ox);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("yaw",   &oy, -180.f, 180.f, "%.0f")) w.sky_orientation_y.store(oy);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("roll",  &oz, -180.f, 180.f, "%.0f")) w.sky_orientation_z.store(oz);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();

        ImGui::TextDisabled("swapping the actual skybox images isn't supported -");
        ImGui::TextDisabled("that needs writing new asset content IDs, which is a");
        ImGui::TextDisabled("lot more fragile than these numeric overrides.");
    }
    ImGui::EndChild();

    if (ui::begin_child_right("atmosphere", 230))
    {
        bool atmo = w.atmosphere_enabled.load();
        if (ImGui::Checkbox("custom atmosphere", &atmo)) { w.atmosphere_enabled.store(atmo); lit::app::config::save(); }
        ImGui::TextDisabled("this is what actually caps draw distance in most");
        ImGui::TextDisabled("modern games - zero density/haze/glare for a clear sky");

        float density = w.atmosphere_density.load();
        float haze    = w.atmosphere_haze.load();
        float glare   = w.atmosphere_glare.load();
        float decay_v = w.atmosphere_decay.load();
        float offset  = w.atmosphere_offset.load();

        ImGui::BeginDisabled(!atmo);
        if (ImGui::SliderFloat("density", &density, 0.f, 1.f,  "%.3f")) w.atmosphere_density.store(density);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("haze",    &haze,    0.f, 10.f, "%.2f")) w.atmosphere_haze.store(haze);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("glare",   &glare,   0.f, 1.f,  "%.2f")) w.atmosphere_glare.store(glare);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("decay",   &decay_v, 0.f, 1.f,  "%.2f")) w.atmosphere_decay.store(decay_v);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        if (ImGui::SliderFloat("offset",  &offset,  0.f, 25.f, "%.1f")) w.atmosphere_offset.store(offset);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        ImVec4 cur = ImGui::ColorConvertU32ToFloat4(w.atmosphere_color.load());
        float col4[4] = { cur.x, cur.y, cur.z, cur.w };
        ImGui::SetNextItemWidth(-1);
        if (ImGui::ColorEdit3("atmosphere color", col4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
            w.atmosphere_color.store(ImGui::ColorConvertFloat4ToU32(ImVec4(col4[0], col4[1], col4[2], 1.f)));
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();
    }
    ImGui::EndChild();
}
