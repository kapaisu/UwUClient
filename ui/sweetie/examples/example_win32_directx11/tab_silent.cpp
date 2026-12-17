#include "gui.h"
#include "gui_colors.h"
#include "../../../../src/features/settings.h"
#include "../../../../src/features/aimbot.h"
#include "../../../../src/roblox/roblox.h"
#include "../../../../src/app/config.h"

void ui::tabs::silent(const TabCategory tab)
{
    if (tab.name != "silent") return;

    auto& s = lit::features::settings().silent_aim;

    if (ui::begin_child_left("main", 280))
    {
        bool enabled    = s.enabled.load();
        bool always_on  = s.always_on.load();
        bool team_check = s.team_check.load();
        bool visualizer = s.visualizer.load();
        bool aim_center = s.aim_at_center.load();
        int  key        = s.key.load();
        int  hitbox     = s.hitbox.load();

        if (ImGui::Checkbox("enabled",     &enabled))    { s.enabled.store(enabled);       lit::app::config::save(); }
        if (ImGui::Checkbox("always on",   &always_on))  { s.always_on.store(always_on);   lit::app::config::save(); }
        if (ImGui::Checkbox("team check",  &team_check)) { s.team_check.store(team_check); lit::app::config::save(); }
        if (ImGui::Checkbox("visualizer",  &visualizer)) { s.visualizer.store(visualizer); lit::app::config::save(); }
        if (ImGui::Checkbox("aim from crosshair (locked-cursor games)", &aim_center)) {
            s.aim_at_center.store(aim_center);
            lit::app::config::save();
        }

        const char* hitboxes[] = { "head", "neck", "upper torso", "lower torso", "root part" };
        if (ImGui::Combo("hitbox", &hitbox, hitboxes, IM_ARRAYSIZE(hitboxes))) {
            s.hitbox.store(hitbox);
            lit::app::config::save();
        }

        ImGui::BeginDisabled(always_on);
        if (ImGui::Keybind("silent key", &key, true)) {
            s.key.store(key);
            lit::app::config::save();
        }
        ImGui::EndDisabled();
    }
    ImGui::EndChild();

    if (ui::begin_child_right("tuning", 280))
    {
        float fov        = s.fov.load();
        float prediction = s.prediction.load();
        float distance   = s.max_distance.load();

        if (ImGui::SliderFloat("fov (px)",     &fov,        0.f, 800.f,   "%.0f"))   s.fov.store(fov);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        if (ImGui::SliderFloat("prediction",   &prediction, 0.f, 0.5f,    "%.2f s")) s.prediction.store(prediction);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        if (ImGui::SliderFloat("max distance", &distance,   50.f, 10000.f, "%.0f"))  s.max_distance.store(distance);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        ImGui::Separator();
        ImGui::TextUnformatted("diagnostics");

        const auto& d = lit::features::aimbot::diag_silent();
        const char* stage_name = "-";
        using Stage = lit::features::aimbot::SilentStage;
        switch (d.stage) {
            case Stage::Disabled:       stage_name = "disabled";            break;
            case Stage::KeyWaiting:     stage_name = "waiting for key";     break;
            case Stage::NoCamera:       stage_name = "no camera (!)";       break;
            case Stage::NoTargets:      stage_name = "no targets in fov";   break;
            case Stage::WriteFailed:    stage_name = "write failed";        break;
            case Stage::Locked:         stage_name = "locked";              break;
        }
        ImGui::Text("stage:       %s", stage_name);
        ImGui::Text("candidates:  %u", d.candidates);
        ImGui::Text("locked ptr:  0x%llX", (unsigned long long)d.locked);
        ImGui::Text("writes:      %u ok / %u failed", d.writes_ok, d.writes_fail);
        ImGui::Text("camera:      0x%llX", (unsigned long long)lit::roblox::ctx().camera);
    }
    ImGui::EndChild();
}
