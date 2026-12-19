#define IMGUI_DEFINE_MATH_OPERATORS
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

}

void ui::tabs::visuals(const TabCategory tab)
{
    if (tab.name != "visuals") return;

    auto& s = lit::features::settings().esp;

    if (ui::begin_child_full("esp", 440))
    {
        ImGui::Columns(2, "esp_grid", false);

        checkbox_cell("esp enabled",        s.enabled);
        checkbox_cell("team check",         s.team_check);
        checkbox_cell("boxes",              s.boxes);
        checkbox_cell("corner box",         s.corner_box);
        checkbox_cell("chams",              s.chams_enabled);
        checkbox_cell("glow chams",         s.glow);
        checkbox_cell("rainbow",            s.rainbow);
        checkbox_cell("color by team",      s.color_by_team);
        checkbox_cell("health bar",         s.health);
        checkbox_cell("names",              s.names);
        checkbox_cell("weapon",             s.weapon);
        checkbox_cell("distance",           s.distance);
        checkbox_cell("tracers",            s.tracers);
        checkbox_cell("skeleton",           s.skeleton);
        checkbox_cell("head dot",           s.head_dot);
        checkbox_cell("offscreen arrows",   s.offscreen_arrows);
        checkbox_cell("fade by distance",   s.fade_by_distance);

        ImGui::Columns(1);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Columns(2, "esp_grid_wide", false);

        int   style = s.chams_style.load();
        static const char* kStyles[] = { "filled", "wireframe", "wireframe + fill" };
        ImGui::SetNextItemWidth(-1);
        if (ImGui::Combo("##chams_style", &style, kStyles, 3)) { s.chams_style.store(style); lit::app::config::save(); }
        ImGui::NextColumn();

        float alpha = s.chams_alpha.load();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##chams_alpha", &alpha, 0.05f, 1.f, "chams opacity %.2f"))
            s.chams_alpha.store(alpha);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::NextColumn();

        const ImVec4 cur_col = ImGui::ColorConvertU32ToFloat4(s.color.load());
        float col4[4] = { cur_col.x, cur_col.y, cur_col.z, cur_col.w };
        ImGui::BeginDisabled(s.rainbow.load() || s.color_by_team.load());
        if (ImGui::ColorEdit4("esp color", col4,
                ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
            s.color.store(ImGui::ColorConvertFloat4ToU32(ImVec4(col4[0], col4[1], col4[2], col4[3])));
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::EndDisabled();
        ImGui::NextColumn();

        float distance = s.max_distance.load();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##max_distance", &distance, 100.f, 10000.f, "render distance %.0f"))
            s.max_distance.store(distance);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
        ImGui::NextColumn();

        ImGui::Columns(1);
    }
    ImGui::EndChild();
}
