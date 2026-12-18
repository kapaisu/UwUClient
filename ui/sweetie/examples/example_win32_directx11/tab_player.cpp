#include "gui.h"
#include "gui_colors.h"
#include "../../../../src/features/settings.h"
#include "../../../../src/app/config.h"

void ui::tabs::player(const TabCategory tab)
{
    if (tab.name != "player") return;

    auto& m = lit::features::settings().movement;

    if (ui::begin_child_left("movement", 280))
    {
        bool fly    = m.fly.load();
        bool noclip = m.noclip.load();
        bool ijump  = m.infinite_jump.load();
        bool ctp    = m.click_teleport.load();
        int  ctp_key = m.click_teleport_key.load();

        if (ImGui::Checkbox("fly (WASD + space/shift)", &fly))    { m.fly.store(fly);             lit::app::config::save(); }
        if (ImGui::Checkbox("noclip",                    &noclip)) { m.noclip.store(noclip);       lit::app::config::save(); }
        if (ImGui::Checkbox("infinite jump",             &ijump))  { m.infinite_jump.store(ijump); lit::app::config::save(); }
        if (ImGui::Checkbox("click teleport",            &ctp))    { m.click_teleport.store(ctp);  lit::app::config::save(); }
        if (ImGui::Keybind("teleport key", &ctp_key, true)) {
            m.click_teleport_key.store(ctp_key);
            lit::app::config::save();
        }
    }
    ImGui::EndChild();

    if (ui::begin_child_right("tuning", 280))
    {
        float ws = m.walk_speed.load();
        float jp = m.jump_power.load();
        float fs = m.fly_speed.load();

        if (ImGui::SliderFloat("walk speed", &ws, 8.f,  500.f, "%.0f")) m.walk_speed.store(ws);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        if (ImGui::SliderFloat("jump power", &jp, 25.f, 500.f, "%.0f")) m.jump_power.store(jp);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();

        if (ImGui::SliderFloat("fly speed",  &fs, 10.f, 500.f, "%.0f")) m.fly_speed.store(fs);
        if (ImGui::IsItemDeactivatedAfterEdit()) lit::app::config::save();
    }
    ImGui::EndChild();
}
