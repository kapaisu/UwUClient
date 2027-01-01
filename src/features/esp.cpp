#define IMGUI_DEFINE_MATH_OPERATORS
#include "esp.h"
#include "scene.h"
#include "settings.h"
#include "../core/log.h"

#include <imgui.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace lit::features::esp {

namespace {

bool project(const Camera& c, float x, float y, float z, ImVec2& out) {
    const auto& m = c.vp;
    const float px = m[0]*x + m[1]*y + m[2] *z + m[3];
    const float py = m[4]*x + m[5]*y + m[6] *z + m[7];
    const float pw = m[12]*x + m[13]*y + m[14]*z + m[15];
    if (pw <= 1e-6f) return false;

    const float inv_w = 1.f / pw;
    out.x = (c.width  * 0.5f) * (px * inv_w + 1.f);
    out.y = (c.height * 0.5f) * (1.f - py * inv_w);
    return true;
}

ImVec2 project_direction(const Camera& c, float x, float y, float z) {
    const auto& m = c.vp;
    float px = m[0]*x + m[1]*y + m[2] *z + m[3];
    float py = m[4]*x + m[5]*y + m[6] *z + m[7];
    float pw = m[12]*x + m[13]*y + m[14]*z + m[15];
    if (pw < 0.f) { px = -px; py = -py; pw = -pw; }
    if (pw < 1e-6f) pw = 1e-6f;
    const float inv_w = 1.f / pw;
    return ImVec2((c.width * 0.5f) * (px * inv_w + 1.f), (c.height * 0.5f) * (1.f - py * inv_w));
}

ImVec2 clamp_to_edge(const ImVec2& center, const ImVec2& dir_point, float width, float height, float margin) {
    ImVec2 d(dir_point.x - center.x, dir_point.y - center.y);
    if (std::fabs(d.x) < 1e-5f && std::fabs(d.y) < 1e-5f) d.x = 1.f;
    const float half_w = width  * 0.5f - margin;
    const float half_h = height * 0.5f - margin;
    const float scale = std::min(
        half_w / std::max(std::fabs(d.x), 1e-5f),
        half_h / std::max(std::fabs(d.y), 1e-5f));
    return ImVec2(center.x + d.x * scale, center.y + d.y * scale);
}

void draw_offscreen_arrow(ImDrawList* dl, const ImVec2& at, const ImVec2& dir, uint32_t col) {
    const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 1e-5f) return;
    const ImVec2 n(dir.x / len, dir.y / len);
    const ImVec2 perp(-n.y, n.x);
    constexpr float size = 10.f;
    const ImVec2 tip  = ImVec2(at.x + n.x * size,        at.y + n.y * size);
    const ImVec2 left = ImVec2(at.x - n.x * size * 0.6f + perp.x * size * 0.6f,
                                at.y - n.y * size * 0.6f + perp.y * size * 0.6f);
    const ImVec2 right= ImVec2(at.x - n.x * size * 0.6f - perp.x * size * 0.6f,
                                at.y - n.y * size * 0.6f - perp.y * size * 0.6f);
    dl->AddTriangleFilled(tip, left, right, IM_COL32(0, 0, 0, 200));
    dl->AddTriangle(tip, left, right, col, 1.5f);
}

ImU32 health_color(float pct) {
    pct = pct < 0.f ? 0.f : (pct > 1.f ? 1.f : pct);
    const float r = pct < 0.5f ? 1.f : (1.f - pct) * 2.f;
    const float g = pct < 0.5f ? pct * 2.f : 1.f;
    return IM_COL32(int(r*255), int(g*255), 0, 255);
}

}

uint32_t with_alpha(uint32_t col, float alpha_mult) {
    const uint32_t a = (uint32_t)(((col >> 24) & 0xFF) * std::clamp(alpha_mult, 0.f, 1.f));
    return (col & 0x00FFFFFFu) | (a << 24);
}

uint32_t rainbow_color(double t) {
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB((float)std::fmod(t * 0.15, 1.0), 0.85f, 1.f, r, g, b);
    return IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), 235);
}

uint32_t team_color(uintptr_t team) {
    if (!team) return IM_COL32(255, 255, 255, 235);
    uint64_t h = (uint64_t)team;
    h ^= h >> 33; h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    const float hue = (float)(h % 360) / 360.f;
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(hue, 0.75f, 1.f, r, g, b);
    return IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), 235);
}

void draw_corner_box(ImDrawList* dl, float tlx, float tly, float brx, float bry,
                      uint32_t col, float thickness) {
    const float len = std::min(brx - tlx, bry - tly) * 0.3f;
    dl->AddLine(ImVec2(tlx, tly), ImVec2(tlx + len, tly), col, thickness);
    dl->AddLine(ImVec2(tlx, tly), ImVec2(tlx, tly + len), col, thickness);
    dl->AddLine(ImVec2(brx, tly), ImVec2(brx - len, tly), col, thickness);
    dl->AddLine(ImVec2(brx, tly), ImVec2(brx, tly + len), col, thickness);
    dl->AddLine(ImVec2(tlx, bry), ImVec2(tlx + len, bry), col, thickness);
    dl->AddLine(ImVec2(tlx, bry), ImVec2(tlx, bry - len), col, thickness);
    dl->AddLine(ImVec2(brx, bry), ImVec2(brx - len, bry), col, thickness);
    dl->AddLine(ImVec2(brx, bry), ImVec2(brx, bry - len), col, thickness);
}

void draw_glow(ImDrawList* dl, float tlx, float tly, float brx, float bry,
               uint32_t col, float alpha_mult) {
    constexpr int kLayers = 4;
    for (int i = kLayers; i >= 1; --i) {
        const float expand = (float)i * 2.5f;
        const float a = alpha_mult * (0.10f * (float)(kLayers - i + 1) / (float)kLayers);
        dl->AddRect(ImVec2(tlx - expand, tly - expand),
                    ImVec2(brx + expand, bry + expand),
                    with_alpha(col, a), 4.f, 0, 3.f);
    }
}

namespace {

void join(ImDrawList* dl, const Camera& cam, const Bone& a, const Bone& b, uint32_t col) {
    if (!a.valid || !b.valid) return;
    ImVec2 sa, sb;
    if (!project(cam, a.x, a.y, a.z, sa)) return;
    if (!project(cam, b.x, b.y, b.z, sb)) return;
    dl->AddLine(sa, sb, col, 1.5f);
}

void draw_skeleton(ImDrawList* dl, const Camera& cam, const Entity& e, uint32_t col) {
    if (e.rig_type == 1) {
        join(dl, cam, e.head,        e.upper_torso, col);
        join(dl, cam, e.upper_torso, e.lower_torso, col);
        join(dl, cam, e.upper_torso, e.l_up_arm,    col);
        join(dl, cam, e.l_up_arm,    e.l_hand,      col);
        join(dl, cam, e.upper_torso, e.r_up_arm,    col);
        join(dl, cam, e.r_up_arm,    e.r_hand,      col);
        join(dl, cam, e.lower_torso, e.l_up_leg,    col);
        join(dl, cam, e.l_up_leg,    e.l_foot,      col);
        join(dl, cam, e.lower_torso, e.r_up_leg,    col);
        join(dl, cam, e.r_up_leg,    e.r_foot,      col);
    } else {
        join(dl, cam, e.head, e.torso, col);
        join(dl, cam, e.torso, e.l_arm, col);
        join(dl, cam, e.torso, e.r_arm, col);
        join(dl, cam, e.torso, e.l_leg, col);
        join(dl, cam, e.torso, e.r_leg, col);
    }
}

void glow_join(ImDrawList* dl, const Camera& cam, const Bone& a, const Bone& b, uint32_t col, float alpha_mult) {
    if (!a.valid || !b.valid) return;
    ImVec2 sa, sb;
    if (!project(cam, a.x, a.y, a.z, sa)) return;
    if (!project(cam, b.x, b.y, b.z, sb)) return;

    constexpr int kLayers = 4;
    for (int i = kLayers; i >= 1; --i) {
        const float thickness = 2.f + (float)i * 3.f;
        const float a_ = alpha_mult * (0.12f * (float)(kLayers - i + 1) / (float)kLayers);
        dl->AddLine(sa, sb, with_alpha(col, a_), thickness);
    }
    dl->AddLine(sa, sb, with_alpha(col, alpha_mult), 1.5f);
}

void draw_character_glow(ImDrawList* dl, const Camera& cam, const Entity& e, uint32_t col, float alpha_mult) {
    if (e.rig_type == 1) {
        glow_join(dl, cam, e.head,        e.upper_torso, col, alpha_mult);
        glow_join(dl, cam, e.upper_torso, e.lower_torso, col, alpha_mult);
        glow_join(dl, cam, e.upper_torso, e.l_up_arm,    col, alpha_mult);
        glow_join(dl, cam, e.l_up_arm,    e.l_hand,      col, alpha_mult);
        glow_join(dl, cam, e.upper_torso, e.r_up_arm,    col, alpha_mult);
        glow_join(dl, cam, e.r_up_arm,    e.r_hand,      col, alpha_mult);
        glow_join(dl, cam, e.lower_torso, e.l_up_leg,    col, alpha_mult);
        glow_join(dl, cam, e.l_up_leg,    e.l_foot,      col, alpha_mult);
        glow_join(dl, cam, e.lower_torso, e.r_up_leg,    col, alpha_mult);
        glow_join(dl, cam, e.r_up_leg,    e.r_foot,      col, alpha_mult);
    } else {
        glow_join(dl, cam, e.head,  e.torso, col, alpha_mult);
        glow_join(dl, cam, e.torso, e.l_arm, col, alpha_mult);
        glow_join(dl, cam, e.torso, e.r_arm, col, alpha_mult);
        glow_join(dl, cam, e.torso, e.l_leg, col, alpha_mult);
        glow_join(dl, cam, e.torso, e.r_leg, col, alpha_mult);
    }

    if (e.head.valid) {
        ImVec2 hp;
        if (project(cam, e.head.x, e.head.y, e.head.z, hp)) {
            constexpr int kLayers = 4;
            for (int i = kLayers; i >= 1; --i) {
                const float r = 4.f + (float)i * 2.f;
                const float a_ = alpha_mult * (0.12f * (float)(kLayers - i + 1) / (float)kLayers);
                dl->AddCircleFilled(hp, r, with_alpha(col, a_));
            }
        }
    }
}

int convex_hull(ImVec2* pts, int n, ImVec2* out) {
    if (n < 3) { for (int i = 0; i < n; ++i) out[i] = pts[i]; return n; }
    std::sort(pts, pts + n, [](const ImVec2& a, const ImVec2& b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    auto cross = [](const ImVec2& o, const ImVec2& a, const ImVec2& b) {
        return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
    };
    int k = 0;
    for (int i = 0; i < n; ++i) {
        while (k >= 2 && cross(out[k - 2], out[k - 1], pts[i]) <= 0) --k;
        out[k++] = pts[i];
    }
    const int lower = k + 1;
    for (int i = n - 2; i >= 0; --i) {
        while (k >= lower && cross(out[k - 2], out[k - 1], pts[i]) <= 0) --k;
        out[k++] = pts[i];
    }
    return k - 1;
}

int project_part_hull(const Camera& cam, const Bone& b, ImVec2* hull_out) {
    if (!b.valid || b.size_x <= 0.f || b.size_y <= 0.f || b.size_z <= 0.f) return 0;
    const float hx = b.size_x * 0.5f, hy = b.size_y * 0.5f, hz = b.size_z * 0.5f;
    const float* m = b.rot;

    ImVec2 screen[8];
    int n = 0;
    for (int ix = -1; ix <= 1; ix += 2)
    for (int iy = -1; iy <= 1; iy += 2)
    for (int iz = -1; iz <= 1; iz += 2) {
        const float lx = ix * hx, ly = iy * hy, lz = iz * hz;
        const float wx = b.x + lx * m[0] + ly * m[1] + lz * m[2];
        const float wy = b.y + lx * m[3] + ly * m[4] + lz * m[5];
        const float wz = b.z + lx * m[6] + ly * m[7] + lz * m[8];
        ImVec2 sp;
        if (project(cam, wx, wy, wz, sp)) screen[n++] = sp;
    }
    if (n < 3) return 0;
    return convex_hull(screen, n, hull_out);
}

struct ChamsDiag {
    uint32_t attempts = 0;
    uint32_t invalid_bone = 0;
    uint32_t zero_size = 0;
    uint32_t hull_ok = 0;
};
ChamsDiag g_chams_diag;

void draw_part_chams(ImDrawList* dl, const Camera& cam, const Bone& b, uint32_t col, int style, float fill_alpha_mult) {
    ++g_chams_diag.attempts;
    if (!b.valid) { ++g_chams_diag.invalid_bone; return; }
    if (b.size_x <= 0.f || b.size_y <= 0.f || b.size_z <= 0.f) { ++g_chams_diag.zero_size; return; }

    ImVec2 hull[16];
    const int n = project_part_hull(cam, b, hull);
    if (n < 3) return;
    ++g_chams_diag.hull_ok;

    if (style == 0) {
        dl->AddConvexPolyFilled(hull, n, with_alpha(col, fill_alpha_mult));
        return;
    }
    if (style == 2) dl->AddConvexPolyFilled(hull, n, with_alpha(col, fill_alpha_mult * 0.35f));
    dl->AddPolyline(hull, n, col, ImDrawFlags_Closed, 1.4f);
}

void draw_chams(ImDrawList* dl, const Camera& cam, const Entity& e, uint32_t col, float ,
                 int style, float fill_alpha_mult) {
    if (e.rig_type == 1) {
        draw_part_chams(dl, cam, e.head,        col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.upper_torso, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.lower_torso, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_up_arm,    col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_hand,      col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_up_arm,    col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_hand,      col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_up_leg,    col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_foot,      col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_up_leg,    col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_foot,      col, style, fill_alpha_mult);
    } else {
        draw_part_chams(dl, cam, e.head,  col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.torso, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_arm, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_arm, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.l_leg, col, style, fill_alpha_mult);
        draw_part_chams(dl, cam, e.r_leg, col, style, fill_alpha_mult);
    }
}

}

void draw(ImDrawList* dl) {
    if (!dl) return;
    const auto& s = settings().esp;
    if (!s.enabled.load()) return;

    std::vector<Entity> ents;
    Camera cam{};
    scene().read(ents, cam);

    if (ents.empty() || cam.width <= 0.f || cam.height <= 0.f) return;

    const float max_d      = s.max_distance.load();
    const bool  draw_boxes = s.boxes.load();
    const bool  corner_box = s.corner_box.load();
    const bool  chams_on   = s.chams_enabled.load();
    const int   chams_style = s.chams_style.load();
    const float chams_alpha = s.chams_alpha.load();
    const bool  glow_on    = s.glow.load();
    const bool  rainbow    = s.rainbow.load();
    const bool  draw_name   = s.names.load();
    const bool  draw_weapon = s.weapon.load();
    const bool  draw_hp    = s.health.load();
    const bool  draw_dist  = s.distance.load();
    const bool  draw_trace = s.tracers.load();
    const bool  draw_skel  = s.skeleton.load();
    const bool  draw_head  = s.head_dot.load();
    const bool  draw_arrow = s.offscreen_arrows.load();
    const bool  team_check = s.team_check.load();
    const bool  fade       = s.fade_by_distance.load();
    const bool  by_team    = s.color_by_team.load();

    const ImU32 rainbow_col = rainbow ? rainbow_color(ImGui::GetTime()) : 0;
    const ImU32 manual_col  = (ImU32)s.color.load();
    const ImVec2 tracer_from(cam.width * 0.5f, cam.height);

    struct Item { const Entity* e; float dist; };
    std::vector<Item> items;
    items.reserve(ents.size());
    for (const auto& e : ents) {
        if (team_check && cam.local_team && e.team == cam.local_team) continue;
        const float dx = e.x - cam.cam_x;
        const float dy = e.y - cam.cam_y;
        const float dz = e.z - cam.cam_z;
        const float d = std::sqrt(dx*dx + dy*dy + dz*dz);
        if (d <= max_d) items.push_back({&e, d});
    }
    std::sort(items.begin(), items.end(),
        [](const Item& a, const Item& b) { return a.dist > b.dist; });

    for (const auto& it : items) {
        const auto& e = *it.e;
        const ImU32 base_col = rainbow ? rainbow_col
                             : by_team ? team_color(e.team)
                             : manual_col;

        ImVec2 head, feet;
        const bool head_ok = project(cam, e.x, e.y + 3.f, e.z, head);
        const bool feet_ok = project(cam, e.x, e.y - 4.f, e.z, feet);

        const bool onscreen = head_ok && feet_ok
            && feet.y >= 0.f && head.y <= cam.height
            && std::max(head.x, feet.x) >= 0.f && std::min(head.x, feet.x) <= cam.width;

        if (!onscreen) {
            if (draw_arrow) {
                const ImVec2 screen_center(cam.width * 0.5f, cam.height * 0.5f);
                const ImVec2 dir_point = project_direction(cam, e.x, e.y, e.z);
                const ImVec2 edge = clamp_to_edge(screen_center, dir_point, cam.width, cam.height, 24.f);
                draw_offscreen_arrow(dl, edge, ImVec2(dir_point.x - screen_center.x, dir_point.y - screen_center.y), base_col);
            }
            continue;
        }

        const float h = feet.y - head.y;
        if (h < 6.f) continue;
        const float w = h * 0.45f;
        const float cx = (head.x + feet.x) * 0.5f;

        const ImVec2 tl(cx - w * 0.5f, head.y);
        const ImVec2 br(cx + w * 0.5f, feet.y);

        const float alpha_mult = fade
            ? std::clamp(1.f - (it.dist / max_d) * 0.6f, 0.4f, 1.f)
            : 1.f;

        if (glow_on) draw_character_glow(dl, cam, e, base_col, alpha_mult);

        if (chams_on) {
            draw_chams(dl, cam, e, base_col, h, chams_style, chams_alpha * alpha_mult);
        }

        if (draw_boxes) {
            if (corner_box) {
                draw_corner_box(dl, tl.x, tl.y, br.x, br.y, with_alpha(IM_COL32(0, 0, 0, 220), alpha_mult), 4.f);
                draw_corner_box(dl, tl.x, tl.y, br.x, br.y, with_alpha(base_col, alpha_mult), 2.f);
            } else {
                dl->AddRect(tl, br, with_alpha(IM_COL32(0, 0, 0, 220), alpha_mult), 0.f, 0, 3.f);
                dl->AddRect(tl, br, with_alpha(base_col, alpha_mult), 0.f, 0, 1.f);
            }
        }

        if (draw_hp && e.max_health > 0.f) {
            const float pct = e.health / e.max_health;
            const ImVec2 bar_tl(tl.x - 6.f, tl.y);
            const ImVec2 bar_br(tl.x - 2.f, br.y);
            dl->AddRectFilled(bar_tl, bar_br, IM_COL32(0, 0, 0, 200));
            const float fill_h = (bar_br.y - bar_tl.y) * pct;
            dl->AddRectFilled(
                ImVec2(bar_tl.x, bar_br.y - fill_h),
                bar_br,
                health_color(pct));
        }

        float name_top = tl.y;
        if (draw_name && !e.name.empty()) {
            const ImVec2 ts = ImGui::CalcTextSize(e.name.c_str());
            const ImVec2 tp(cx - ts.x * 0.5f, name_top - ts.y - 2.f);
            dl->AddText(ImVec2(tp.x + 1, tp.y + 1), IM_COL32(0, 0, 0, 220), e.name.c_str());
            dl->AddText(tp, IM_COL32(255, 255, 255, 235), e.name.c_str());
            name_top = tp.y;
        }

        if (draw_weapon && !e.weapon.empty()) {
            const ImVec2 ts = ImGui::CalcTextSize(e.weapon.c_str());
            const ImVec2 tp(cx - ts.x * 0.5f, name_top - ts.y - 2.f);
            dl->AddText(ImVec2(tp.x + 1, tp.y + 1), IM_COL32(0, 0, 0, 220), e.weapon.c_str());
            dl->AddText(tp, IM_COL32(255, 210, 120, 235), e.weapon.c_str());
        }

        if (draw_dist) {
            char buf[24];
            std::snprintf(buf, sizeof(buf), "%.0fm", it.dist);
            const ImVec2 ts = ImGui::CalcTextSize(buf);
            const ImVec2 tp(cx - ts.x * 0.5f, br.y + 2.f);
            dl->AddText(ImVec2(tp.x + 1, tp.y + 1), IM_COL32(0, 0, 0, 220), buf);
            dl->AddText(tp, IM_COL32(200, 200, 210, 235), buf);
        }

        if (draw_trace) {
            dl->AddLine(tracer_from, ImVec2(cx, br.y), with_alpha(base_col, alpha_mult * 0.75f), 1.f);
        }

        if (draw_skel) draw_skeleton(dl, cam, e, with_alpha(base_col, alpha_mult));

        if (draw_head && e.head.valid) {
            ImVec2 hp;
            if (project(cam, e.head.x, e.head.y, e.head.z, hp)) {
                dl->AddCircleFilled(hp, 3.f, with_alpha(IM_COL32(0, 0, 0, 220), alpha_mult));
                dl->AddCircleFilled(hp, 2.f, with_alpha(base_col, alpha_mult));
            }
        }
    }

    if (chams_on) {
        static std::chrono::steady_clock::time_point last_log{};
        const auto now = std::chrono::steady_clock::now();
        if (now - last_log >= std::chrono::milliseconds(1000)) {
            last_log = now;
            std::ostringstream ss;
            ss << "[chams] attempts=" << g_chams_diag.attempts
               << " invalid_bone=" << g_chams_diag.invalid_bone
               << " zero_size=" << g_chams_diag.zero_size
               << " hull_ok=" << g_chams_diag.hull_ok
               << " style=" << chams_style << " alpha=" << chams_alpha;
            core::log::line(ss.str());
            g_chams_diag = {};
        }
    }
}

}
