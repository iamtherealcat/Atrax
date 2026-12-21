#pragma once
#include "draw.hpp"
#include "../settings/layout.hpp"
#include <map>
#include <cstring>

namespace studio {
using S = std::string;
inline std::vector<S> split(const S &s, char c = '|') {
    std::vector<S> out;
    size_t p = 0;
    while (p <= s.size()) {
        auto q = s.find(c, p);
        out.push_back(s.substr(p, q - p));
        if (q == S::npos)
            break;
        p = q + 1;
    }
    return out;
}
inline C hsv(float h, float s = 1, float v = 1, float a = 1) {
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(h, s, v, r, g, b);
    return ImGui::ColorConvertFloat4ToU32({r, g, b, a});
}
inline S hexRGB(C c) {
    char s[10];
    snprintf(s, sizeof s, "#%02X%02X%02X", c & 255, (c >> 8) & 255, (c >> 16) & 255);
    return s;
}
struct Value {
    float amount = 0, over = 0, pressed = 0, active = 0;
    unsigned idx = 0;
    C tint = white;
    S key = "None";
    bool on = false, init = false;
    int mask = 0;
};
struct Controls : Surface {
    using Surface::Surface;
    std::map<int, Value> values;
    Value &state(int id, float initial = 0, C color = white) {
        auto &v = values[id];
        if (!v.init) {
            v.init = true;
            v.on = initial > 0;
            v.active = v.on;
            v.amount = initial;
            v.tint = color;
        }
        return v;
    }
    int pickerStyle = 0;
    int tab = 0, sub = 0, held = -1, open = -1, popType = 0, popId = -1, dragPart = 0;
    float zoom = 1, opacity = 1, scroll[80]{}, dest[80]{}, pageStart = -1.f, since = 0, vel = 18, opening = 0,
          flash = 0, light = 0;
    bool day = false, rainbow = false;
    C accent = theme, ink = white, dim = rgb(0x858597), surface = rgb(0x17171e), well = rgb(0x101017);
    S note;
    std::vector<S> items;
    V anchor{};
    float popW = 0, popH = 0, hue = 0, satv = 0, lum = 1, alpha = 1;
    char search[64]{}, entry[64]{"input text"};
    void toast(S s) {
        flash = now + 2.25f;
        note = s;
    }
    void go(int p) {
        if (tab != p) {
            tab = p;
            sub = 0;
            pageStart = now;
            held = -1;
            open = -1;
        }
    }
    void secondary(int p) {
        if (sub != p) {
            sub = p;
            pageStart = now;
        }
    }
    float transition() const { return smooth((now - pageStart) / .245f); }
    void reveal(int start, float dy = 9, float dx = 0) {
        float u = transition();
        tint(start, u, dx * (1 - u), dy * (1 - u));
    }
    void arrow(float x, float y, C color, float k = 1) {
        line(x - 4, y - k * 2, x, y + k * 2, color, 1.3f);
        line(x, y + k * 2, x + 4, y - k * 2, color, 1.3f);
    }
    float wheel(int i, float x, float y, float w, float h, float limit, float step = 43) {
        auto &io = ImGui::GetIO();
        if (hot(x, y, w, h) && !io.KeyCtrl)
            dest[i] -= io.MouseWheel * step;
        dest[i] = std::clamp(dest[i], 0.f, std::max(0.f, limit));
        return chase(scroll[i], dest[i], vel);
    }
    void bar(int id, float x, float y, float h, float limit, C col, float width = 3) {
        if (limit <= 0)
            return;
        float grip = std::max(16.f, h * h / (h + limit));
        if (click(x - 4, y, width + 8, h))
            held = 100000 + id;
        if (held == 100000 + id)
            dest[id] = limit * sat((ImGui::GetMousePos().y - y - grip / 2) / (h - grip));
        box(x, y, width, h, fade(col, .1f), width / 2);
        box(x, y + (h - grip) * sat(scroll[id] / limit), width, grip, col, width / 2);
    }
    float over(int id, float x, float y, float w, float h) {
        return chase(values[id].over, hot(x, y, w, h) ? 1.f : 0.f, vel);
    }
    void motion(int id, float x, float y, float w, float h) {
        auto &v = values[id];
        over(id, x, y, w, h);
        chase(v.pressed, hot(x, y, w, h) && ImGui::IsMouseDown(0) ? 1.f : 0.f, 26);
    }
    void toggle(int id, float x, float y, float w, float h, bool initial = false) {
        auto &v = state(id, initial);
        motion(id, x, y, w, h);
        if (click(x, y, w, h))
            v.on = !v.on;
        chase(v.active, v.on ? 1.f : 0.f, vel);
    }
    void pill(int id, float x, float cy, float w, float h, C base, C fill, bool symbols = false) {
        auto &v = values[id];
        float k = v.active;
        float xx = x + h * .5f + (w - h) * k;
        box(x, cy - h * .5f, w, h, mix(base, fill, k), h * .5f);
        float rad = h * .39f - v.pressed;
        glow(xx, cy, h, fill, k * .12f);
        dot(xx, cy, rad, symbols ? mix(rgb(0x393844), accent, k) : mix(mix(dim, white, .24f), white, k));
        if (symbols) {
            tick(xx, cy, fade(white, k), .86f);
            line(xx - 3, cy - 3, xx + 3, cy + 3, fade(white, 1 - k));
            line(xx + 3, cy - 3, xx - 3, cy + 3, fade(white, 1 - k));
        }
    }
    void check(int id, float x, float cy, float size, C base, C fill, C fg = white, float r = 3,
               bool shade = false) {
        auto &v = values[id];
        float k = v.active;
        float y = cy - size / 2;
        if (shade)
            grad(x, y, size, size, mix(base, fill, k), mix(base, mix(fill, black, .7f), k), true, r);
        else
            box(x, y, size, size, mix(base, fill, k), r);
        edge(x, y, size, size, fade(ink, .07f + v.over * .19f), r);
        tick(x + size / 2, cy, fade(fg, k), size / 16 * (.65f + .35f * k) - .06f * v.pressed);
    }
    float range(int id, float x, float y, float width, float height, float initial) {
        auto &v = state(id, initial);
        motion(id, x, y, width, height);
        if (click(x, y, width, height))
            held = id;
        if (id == held)
            v.amount = sat((ImGui::GetMousePos().x - x) / width);
        return v.amount;
    }
    void rail(float x, float y, float w, float amount, float thick, float radius, C base, C fill, C handle,
              bool rect = false) {
        float end = x + radius + (w - 2 * radius) * sat(amount);
        box(x, y - thick / 2, w, thick, base, thick / 2);
        box(x, y - thick / 2, end - x, thick, fill, thick / 2);
        if (rect)
            box(end - radius * .54f, y - radius, radius * 1.08f, radius * 2, handle, 1.7f);
        else
            dot(end, y, radius, handle);
    }
    void spectrum(float x, float y, float w, float h, bool vertical = false) {
        for (int i = 0; i < 6; i++)
            grad(x + (vertical ? 0 : w * i / 6), y + (vertical ? h * i / 6 : 0), vertical ? w : w / 6 + .45f,
                 vertical ? h / 6 + .45f : h, hsv(i / 6.f), hsv((i + 1) / 6.f), vertical);
    }
    void popup(int id, int type, float x, float y, float w, float h, S options = "") {
        if (type == 2) {
            if (pickerStyle == 1) {
                w = 260;
                h = 254;
                x = (W - w) * .5f;
                y = (H - h) * .5f + 20;
            }
            if (pickerStyle == 2) {
                w = 185;
                h = 255;
            }
            if (pickerStyle == 3) {
                w = 216;
                h = 158;
            }
            if (pickerStyle == 4) {
                w = 181;
                h = 102;
                x = (W - w) * .5f;
                y = (H - h) * .5f;
            }
        }
        open = popId = id;
        popType = type;
        opening = 0;
        since = now;
        items = split(options);
        popW = w;
        popH = h;
        anchor = {std::clamp(x, 4.f, W - w - 4), std::clamp(y, 4.f, H - h - 4)};
        auto col = ImGui::ColorConvertU32ToFloat4(values[id].tint);
        ImGui::ColorConvertRGBtoHSV(col.x, col.y, col.z, hue, satv, lum);
        alpha = col.w;
    }
    void pick(int id, float x, float y, C init, float sz = 16, float width = 0) {
        auto &v = state(id, 0, init);
        if (!width)
            width = sz;
        float t = over(id, x - 3, y - 3, width + 6, sz + 6);
        box(x, y, width, sz, v.tint, 3);
        edge(x, y, width, sz, fade(white, .08f + t * .42f), 3);
        if (click(x - 3, y - 3, width + 6, sz + 6))
            popup(id, 2, x, y + sz + 5, 226, 242);
    }
    S select(int id, float x, float y, float w, float h, const S &options, bool multi = false) {
        auto &v = state(id);
        auto list = split(options);
        motion(id, x, y, w, h);
        if (click(x, y, w, h))
            popup(id, multi ? 1 : 0, x, y + h + 3, std::max(110.f, w), 10 + list.size() * 26.f, options);
        if (!multi)
            return list[v.idx % list.size()];
        S result;
        for (int k = 0; k < int(list.size()); k++)
            if (v.mask & (1 << k)) {
                if (result.size())
                    result += ", ";
                result += list[k];
            }
        return result.empty() ? "None" : result;
    }
    void gear(int id, float x, float cy, float size, C c) {
        float t = over(id, x - 10, cy - 10, 20, 20);
        icon(x, cy, 0xf013, size, mix(c, accent, t));
        state(id);
        if (click(x - 10, cy - 10, 20, 20))
            popup(id, 3, x - 112, cy + 14, 232, 153);
    }
    void modal() {
        if (popId < 0)
            return;
        float v = chase(opening, open < 0 ? 0.f : 1.f, 22);
        if (open < 0 && v < .005f) {
            popId = -1;
            return;
        }
        allow = (open >= 0 && since != now);
        float x = anchor.x, y = anchor.y, w = popW, h = popH;
        if (allow && ((ImGui::IsMouseClicked(0) && !hot(x, y, w, h)) || ImGui::IsKeyPressed(ImGuiKey_Escape)))
            open = -1;
        int start = dl->VtxBuffer.Size;
        auto &a = values[popId];
        halo(x, y, w, h, 7, black, .62f);
        box(x, y, w, h, surface, 7);
        edge(x, y, w, h, fade(ink, .09f), 7);
        if (popType < 2) {
            for (int j = 0; j < int(items.size()); j++) {
                float yy = y + 5 + j * 26;
                bool selected = popType ? (a.mask & (1 << j)) != 0 : int(a.idx) == j;
                float k = hover(700 + j, x + 5, yy, w - 10, 26);
                box(x + 5, yy, w - 10, 25, fade(accent, k * .12f + (selected ? .09f : 0)), 4);
                txt(x + 11, yy + 6, items[j], 13, selected ? accent : mix(dim, ink, .68f + k));
                if (selected)
                    tick(x + w - 14, yy + 13, accent, .8f);
                if (click(x + 5, yy, w - 10, 26)) {
                    if (popType)
                        a.mask ^= 1 << j;
                    else {
                        a.idx = j;
                        open = -1;
                    }
                }
            }
        } else if (popType == 2) {
            float u = x + 12, b = y + 12, r = 172;
            if (pickerStyle) {
                bool vertical = pickerStyle == 1;
                bool small = pickerStyle == 4;
                float px = vertical ? x + 70 : x + 10, py = y + 10, pw = vertical ? 180 : w - 20,
                      ph = vertical           ? 180
                           : pickerStyle == 2 ? 166
                           : small            ? 62
                                              : 100;
                float hx = vertical ? x + 16 : px, hy = vertical ? py : py + ph + 10, hw = vertical ? 15 : pw,
                      hh = vertical ? ph
                           : small  ? 6
                                    : 9;
                float ax = vertical ? x + 42 : hx, ay = vertical ? py : hy + (small ? 13 : 18);
                if (click(px, py, pw, ph))
                    dragPart = 1;
                if (click(hx, hy, hw, hh))
                    dragPart = 2;
                if (click(ax, ay, hw, hh))
                    dragPart = 3;
                auto p = ImGui::GetMousePos();
                if (dragPart == 1) {
                    satv = sat((p.x - px) / pw);
                    lum = 1 - sat((p.y - py) / ph);
                }
                if (dragPart == 2)
                    hue = sat(vertical ? (p.y - hy) / hh : (p.x - hx) / hw);
                if (dragPart == 3)
                    alpha = 1 - sat(vertical ? (p.y - ay) / hh : (p.x - ax) / hw);
                if (dragPart)
                    a.tint = hsv(hue, satv, lum, alpha);
                grad(px, py, pw, ph, white, hsv(hue), false, 4);
                grad(px, py, pw, ph, 0, black, true, 4);
                spectrum(hx, hy, hw, hh, vertical);
                grad(ax, ay, hw, hh, hsv(hue, satv, lum), fade(dim, .2f), vertical);
                for (int j = 0; j < 2; j++) {
                    float pct = j ? 1 - alpha : hue;
                    float cx = (j ? ax : hx) + hw * (vertical ? .5f : pct),
                          cy = (j ? ay : hy) + hh * (vertical ? pct : .5f);
                    dot(cx, cy, 6, fade(black, .5f));
                    dot(cx, cy, 4.7f, white);
                }
                dl->AddCircle({px + pw * satv, py + ph * (1 - lum)}, 4.5f, white, 20, 1.8f);
                if (vertical) {
                    box(x + 14, y + 201, w - 28, 39, well, 4);
                    char s[14];
                    snprintf(s, sizeof s, "%s%02X", hexRGB(a.tint).c_str(), unsigned(a.tint >> 24));
                    txt(x + 24, y + 213, s, 15, ink);
                }
                if (pickerStyle == 2) {
                    C cols[] = {white, rgb(0xb17979), rgb(0x84a685), rgb(0x593737), rgb(0x64b58b), accent};
                    for (int j = 0; j < 6; j++) {
                        float left = x + 10 + j * 29;
                        box(left, y + 220, 19, 19, cols[j], 3);
                        if (click(left, y + 220, 19, 19)) {
                            a.tint = cols[j];
                            auto c = ImGui::ColorConvertU32ToFloat4(a.tint);
                            ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, hue, satv, lum);
                            alpha = 1;
                        }
                    }
                }
            } else {
                auto m = ImGui::GetMousePos();
                if (click(u, b, r, r))
                    dragPart = 1;
                if (click(u + 177, b, 11, r))
                    dragPart = 2;
                if (click(u + 193, b, 10, r))
                    dragPart = 3;
                if (dragPart == 1) {
                    satv = sat((m.x - u) / r);
                    lum = 1 - sat((m.y - b) / r);
                }
                if (dragPart == 2)
                    hue = sat((m.y - b) / r);
                if (dragPart == 3)
                    alpha = 1 - sat((m.y - b) / r);
                if (dragPart)
                    a.tint = hsv(hue, satv, lum, alpha);
                grad(u, b, r, r, white, hsv(hue), false, 5);
                grad(u, b, r, r, 0, black, true, 5);
                spectrum(u + 177, b, 11, r, true);
                for (int j = 0; j < 34; j++) {
                    box(u + 193, b + j * 5, 10, 5, rgb(0x777777));
                    box(u + 193 + (j % 2) * 5, b + j * 5, 5, 5, rgb(0xcccccc));
                }
                grad(u + 193, b, 10, r, hsv(hue, satv, lum), 0, true);
                for (int j = 0; j < 2; j++)
                    edge(u + 175 + j * 16, b + r * (j ? 1 - alpha : hue) - 2, 15, 5, white, 1, 1.5f);
                dot(u + satv * r, b + (1 - lum) * r, 5, black);
                dot(u + satv * r, b + (1 - lum) * r, 4, white);
                dot(u + satv * r, b + (1 - lum) * r, 3, a.tint);
                box(u, b + 182, 202, 36, well, 4);
                txt(u + 10, b + 193, hexRGB(a.tint), 14, ink);
                box(u + 166, b + 189, 26, 22, a.tint, 4);
            }
        } else {
            for (int j = 0; j < 3; j++) {
                float yy = y + 10 + j * 45;
                txt(x + 14, yy + 10, j == 0 ? "Keybind" : j == 1 ? "Mode" : "Value in bind", 13, dim);
                box(x + 115, yy, 103, 34, well, 5);
                if (j == 0) {
                    mid(x + 166, yy + 17, a.key, 13, ink);
                    if (click(x + 115, yy, 103, 34))
                        a.key = "...";
                    if (a.key == "...")
                        for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_MouseLeft; key++)
                            if (ImGui::IsKeyPressed((ImGuiKey)key, false))
                                a.key = key == ImGuiKey_Escape ? "None" : ImGui::GetKeyName((ImGuiKey)key);
                } else if (j == 1) {
                    mid(x + 166, yy + 17, a.idx % 2 ? "Toggle" : "Holding", 13, ink);
                    if (click(x + 115, yy, 103, 34))
                        a.idx ^= 1;
                } else {
                    if (click(x + 115, yy, 103, 34))
                        a.on = !a.on;
                    chase(a.active, a.on, vel);
                    pill(popId, x + 163, yy + 17, 42, 23, dim, accent, true);
                }
            }
        }
        tint(start, v, 0, -6 * (1 - v));
    }
};
} // namespace studio
