#pragma once
#include "../widgets/controls.hpp"

namespace studio {
struct Screen : Controls {
    using Controls::Controls;
    bool favorite[32]{}, saved = false, compact = false;
    float posX[20]{}, posY[20]{}, grabX = 0, grabY = 0;
    int moving = -1, mode = 0;
    std::map<int, Value> profile;
    void save() {
        profile = values;
        saved = true;
        toast("Profile saved");
    }
    void restore() {
        if (saved)
            values = profile;
        toast(saved ? "Profile loaded" : "No saved profile");
    }
    void esp(float x, float y, float w, float h, bool title = true) {
        box(x, y, w, h, well, 15);
        if (title) {
            txt(x + 15, y + 15, "ESP PREVIEW", 13, ink);
            txt(x + 15, y + h - 30, "DRAG & DROP", 13, dim);
        }
        float cx = x + w / 2, cy = y + h * .5f;
        for (float a : {-1.f, 1.f})
            for (float b : {-1.f, 1.f}) {
                line(cx + a * 34, cy + b * 77, cx + a * 34, cy + b * 26, ink);
                line(cx + a * 34, cy + b * 77, cx + a * 12, cy + b * 77, ink);
            }
        auto labels = split("NICKNAME|WEAPON|DISTANCE|FLASH|BLIND|LC|MONEY|SCOPE|PING|KD");
        for (int j = 0; j < 12; j++) {
            bool stick = j >= 10;
            float u = cx + (j < 2 ? 0.f : j < 6 ? -75.f : j < 10 ? 76.f : j == 10 ? -47.f : 47.f);
            float z = cy + (j < 2 ? (j ? -1.f : 1.f) * -92.f : stick ? 0.f : -72.f + (j - 2) % 4 * 15);
            float a = u + posX[j], b = z + posY[j], ww = stick ? 5.f : 24.f, hh = stick ? 78.f : 7.f;
            if (moving < 0 && click(a - ww, b - hh, ww * 2, hh * 2)) {
                auto m = ImGui::GetMousePos();
                moving = j;
                grabX = m.x - a;
                grabY = m.y - b;
            }
            if (moving == j) {
                auto m = ImGui::GetMousePos();
                posX[j] = std::clamp(m.x - grabX, x + ww, x + w - ww) - u;
                posY[j] = std::clamp(m.y - grabY, y + hh, y + h - hh) - z;
                a = u + posX[j];
                b = z + posY[j];
            }
            float hi = hover(830 + j, a - ww, b - hh, ww * 2, hh * 2);
            if (stick)
                box(a - 1.5f, b - 77, 3, 154, mix(j == 10 ? rgb(0x89e2a2) : rgb(0x919ee7), white, hi));
            else
                mid(a, b, labels[j], 9.5f, mix(ink, accent, hi));
        }
    }
    void paint();
    void draw() {
        now += ImGui::GetIO().DeltaTime;
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({W, H});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin("##surface", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollWithMouse);
        dl = ImGui::GetWindowDrawList();
        if (!ImGui::IsMouseDown(0)) {
            held = -1;
            dragPart = 0;
            moving = -1;
        }
        allow = open < 0;
        auto actionsBefore = actions;
        drag = hot(0, 0, W, 35) && ImGui::IsMouseClicked(0);
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && open < 0 && !ImGui::GetIO().WantTextInput)
            close = true;
        if (ImGui::IsKeyPressed(ImGuiKey_F5, false))
            save();
        if (ImGui::IsKeyPressed(ImGuiKey_F9, false))
            restore();
        chase(light, day, 14);
        if (rainbow)
            accent = hsv(fmodf(now * .12f, 1.f), .76f, 1);
        int first = dl->VtxBuffer.Size;
        paint();
        drag = drag && actionsBefore == actions;
        modal();
        if (flash > now) {
            float v = std::min(smooth((flash - now) * 5), smooth((now - (flash - 2.25f)) * 6));
            float x = W - 247 + 45 * (1 - v);
            int p = dl->VtxBuffer.Size;
            box(x, H - 55, 236, 42, well, 6);
            box(x, H - 55, 3, 42, accent, 2);
            txt(x + 14, H - 41, note, 14, ink);
            box(x + 4, H - 15, 230 * (flash - now) / 2.25f, 2, accent, 2);
            tint(p, v);
        }
        tint(first, opacity * smooth(now / .18f));
        ImGui::End();
        ImGui::PopStyleVar(2);
    }
};
} // namespace studio
