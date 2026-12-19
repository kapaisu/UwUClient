#include "gui.h"
#include "gui_colors.h"
#include "../../../../src/features/settings.h"
#include "../../../../src/app/config.h"

namespace {

void checkbox_cell(const char* label, std::atomic<bool>& val)
{
    bool v = val.load();
    if (ImGui::Checkbox(label, &v)) { val.store(v); lit::app::config::save(); }
    ImGui::NextColumn();
}

void slider_cell(const char* fmt, std::atomic<float>& val, float lo, float hi)
{
    float v = val.load();
    ImGui::SetNextItemWidth(-1);
    char id[64];
    snprintf(id, sizeof(id), "##%s", fmt);
    if (ImGui::SliderFloat(id, &v, lo, hi, fmt)) val.store(v);
    if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
    ImGui::NextColumn();
}

void color_cell(const char* label, std::atomic<uint32_t>& color_store)
{
    ImVec4 cur = ImGui::ColorConvertU32ToFloat4(color_store.load());
    float col4[4] = { cur.x, cur.y, cur.z, cur.w };
    ImGui::SetNextItemWidth(-1);
    if (ImGui::ColorEdit3(label, col4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
        color_store.store(ImGui::ColorConvertFloat4ToU32(ImVec4(col4[0], col4[1], col4[2], 1.f)));
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
    ImGui::NextColumn();
}

void section_label(const char* text)
{
    ImGui::Spacing();
    ImGui::TextColored(ui::colors::main, "%s", text);
    ImGui::Separator();
}

}

void ui::tabs::world(const TabCategory tab)
{
    if (tab.name != "world") return;

    auto& w = lit::features::settings().world;

    if (ui::begin_child_left("world_left", 560))
    {
        section_label("toggles");
        ImGui::Columns(2, "world_toggles_grid", false);
        checkbox_cell("custom fog",               w.fog_enabled);
        checkbox_cell("custom time of day",       w.time_enabled);
        checkbox_cell("custom brightness",        w.brightness_enabled);
        checkbox_cell("disable shadows",          w.shadows_disabled);
        checkbox_cell("custom exposure",          w.exposure_enabled);
        checkbox_cell("custom reflections",       w.env_scale_enabled);
        checkbox_cell("custom sun/moon latitude", w.latitude_enabled);
        checkbox_cell("custom color shift",       w.color_shift_enabled);
        checkbox_cell("custom ambient",           w.ambient_enabled);
        checkbox_cell("custom outdoor ambient",   w.outdoor_ambient_enabled);
        checkbox_cell("custom sky",               w.sky_enabled);
        checkbox_cell("rotate skybox",            w.sky_orientation_enabled);
        checkbox_cell("custom atmosphere",        w.atmosphere_enabled);
        ImGui::Columns(1);

        section_label("fog");
        ImGui::BeginDisabled(!w.fog_enabled.load());
        ImGui::Columns(2, "world_fog_grid", false);
        slider_cell("fog start %.0f", w.fog_start, 0.f, 2000.f);
        slider_cell("fog end %.0f",   w.fog_end,   0.f, 100000.f);
        color_cell("fog color", w.fog_color);
        ImGui::NextColumn();
        ImGui::Columns(1);
        ImGui::EndDisabled();

        section_label("lighting");
        ImGui::Columns(2, "world_lighting_grid", false);
        ImGui::BeginDisabled(!w.time_enabled.load());
        slider_cell("clock time %.1fh", w.clock_time, 0.f, 24.f);
        ImGui::EndDisabled();
        ImGui::NextColumn();
        ImGui::BeginDisabled(!w.brightness_enabled.load());
        slider_cell("brightness %.1f", w.brightness, 0.f, 10.f);
        ImGui::EndDisabled();
        ImGui::NextColumn();
        ImGui::BeginDisabled(!w.exposure_enabled.load());
        slider_cell("exposure %.2f", w.exposure_compensation, -5.f, 5.f);
        ImGui::EndDisabled();
        ImGui::NextColumn();
        ImGui::BeginDisabled(!w.latitude_enabled.load());
        slider_cell("latitude %.1f", w.geographic_latitude, -90.f, 90.f);
        ImGui::EndDisabled();
        ImGui::NextColumn();
        ImGui::BeginDisabled(!w.env_scale_enabled.load());
        slider_cell("diffuse scale %.2f",  w.env_diffuse_scale,  0.f, 1.f);
        ImGui::NextColumn();
        slider_cell("specular scale %.2f", w.env_specular_scale, 0.f, 1.f);
        ImGui::EndDisabled();
        ImGui::NextColumn();
        ImGui::Columns(1);

        section_label("color / ambient");
        ImGui::Columns(4, "world_color_grid", false);
        ImGui::BeginDisabled(!w.color_shift_enabled.load());
        color_cell("top",    w.color_shift_top);
        color_cell("bottom", w.color_shift_bottom);
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!w.ambient_enabled.load());
        color_cell("ambient color", w.ambient_color);
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!w.outdoor_ambient_enabled.load());
        color_cell("outdoor ambient color", w.outdoor_ambient_color);
        ImGui::EndDisabled();
        ImGui::Columns(1);
    }
    ImGui::EndChild();

    if (ui::begin_child_right("world_right", 700))
    {
        section_label("sky");
        ImGui::BeginDisabled(!w.sky_enabled.load());
        ImGui::Columns(3, "world_sky_grid", false);
        slider_cell("star count %.0f", w.star_count,        0.f, 10000.f);
        slider_cell("sun size %.1f",   w.sun_angular_size,  0.f, 50.f);
        slider_cell("moon size %.1f",  w.moon_angular_size, 0.f, 50.f);
        ImGui::Columns(1);
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::BeginDisabled(!w.sky_orientation_enabled.load());
        ImGui::Columns(3, "world_sky_orient_grid", false);
        slider_cell("pitch %.0f", w.sky_orientation_x, -180.f, 180.f);
        slider_cell("yaw %.0f",   w.sky_orientation_y, -180.f, 180.f);
        slider_cell("roll %.0f",  w.sky_orientation_z, -180.f, 180.f);
        ImGui::Columns(1);
        ImGui::EndDisabled();
        ImGui::TextDisabled("swapping skybox images isn't supported - needs new asset content IDs");

        section_label("atmosphere");
        ImGui::TextDisabled("caps draw distance in most modern games - zero density/haze/glare for a clear sky");
        ImGui::BeginDisabled(!w.atmosphere_enabled.load());
        ImGui::Columns(3, "world_atmo_grid", false);
        slider_cell("density %.3f", w.atmosphere_density, 0.f, 1.f);
        slider_cell("haze %.2f",    w.atmosphere_haze,    0.f, 10.f);
        slider_cell("glare %.2f",   w.atmosphere_glare,   0.f, 1.f);
        slider_cell("decay %.2f",   w.atmosphere_decay,   0.f, 1.f);
        slider_cell("offset %.1f",  w.atmosphere_offset,  0.f, 25.f);
        color_cell("atmosphere color", w.atmosphere_color);
        ImGui::Columns(1);
        ImGui::EndDisabled();

        section_label("terrain");
        {
            bool water_on = w.terrain_water_enabled.load();
            if (ImGui::Checkbox("water override", &water_on)) { w.terrain_water_enabled.store(water_on); lit::app::config::save(); }
            ImGui::BeginDisabled(!water_on);
            ImGui::Columns(2, "world_terrain_water_grid", false);
            color_cell("water color", w.terrain_water_color);
            slider_cell("transparency %.2f", w.terrain_water_transparency, 0.f, 1.f);
            slider_cell("reflectance %.2f",  w.terrain_water_reflectance,  0.f, 1.f);
            slider_cell("wave size %.2f",    w.terrain_water_wave_size,    0.f, 1.f);
            slider_cell("wave speed %.0f",   w.terrain_water_wave_speed,   0.f, 100.f);
            ImGui::Columns(1);
            ImGui::EndDisabled();

            bool grass_on = w.terrain_grass_enabled.load();
            if (ImGui::Checkbox("grass length override", &grass_on)) { w.terrain_grass_enabled.store(grass_on); lit::app::config::save(); }
            ImGui::BeginDisabled(!grass_on);
            ImGui::Columns(2, "world_terrain_grass_grid", false);
            slider_cell("grass length %.2f", w.terrain_grass_length, 0.f, 1.f);
            ImGui::Columns(1);
            ImGui::EndDisabled();
        }
    }
    ImGui::EndChild();
}
