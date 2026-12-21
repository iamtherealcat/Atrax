#include "headers/screen.hpp"
namespace studio {
void Screen::paint() {
    ink = rgb(0xeeeef1);
    dim = rgb(0x797785);
    well = rgb(0x101014);
    surface = rgb(0x17161c);
    box(0, 0, W, 83, fade(rgb(0x322c29), .91f), 4);
    box(0, 0, 26, 83, well, 4);
    for (int j = 0; j < 3; j++)
        dot(13, 34 + 7 * j, 1.8f, ink);
    if (click(0, 0, 26, 83))
        compact = !compact;
    auto labels = split("LEGITBOT|PLAYERS|VISUALS|MISC|CONFIG|LUA");
    int xx[] = {78, 167, 254, 338, 426, 498};
    for (int j = 0; j < 6; j++) {
        float x = xx[j], u = chase(anim[j], tab == j, 17), h = hover(30 + j, x - 7, 18, 77, 47);
        if (j == 4)
            line(401, 23, 401, 60, fade(white, .08f));
        glow(x + 29, 42, 37, accent, .085f * u);
        txt(x, 33, labels[j], 16.8f, mix(dim, accent, u + h * .55f));
        if (click(x - 7, 18, 77, 47))
            go(j);
    }
    int base = dl->VtxBuffer.Size;
    float amount = chase(anim[12], !compact, 19);
    box(0, 93, W, 531, fade(rgb(0x111115), .98f), 4);
    clip(10, 109, 640, 499);
    int begin = dl->VtxBuffer.Size;
    float limit = tab == 0 ? 56 : tab == 1 ? 130 : tab == 4 ? 0 : 85;
    float offset = wheel(tab, 0, 93, W, 531, limit);
    auto group = [&](int j, float x, float y, S data) {
        int id = 1000 + tab * 500 + 50 * j;
        float h = 0;
        auto rows = split(data, ';');
        for (auto &row : rows)
            h += row[0] == 's' || row[0] == 'h' || row[0] == 'r' ? 50
                 : row[0] == 'd' || row[0] == 'm'                ? 44
                                                                 : 36;
        y -= offset;
        box(x, y, 304, h, surface, 3);
        edge(x, y, 304, h, rgb(0x25242b), 3);
        for (auto row : rows) {
            auto r = split(row, ':');
            char c = r[0][0];
            id++;
            auto &a = state(id, c == 's' || c == 'r' || c == 'h' ? std::stof(r[2]) : c == '+');
            if (c == 's' || c == 'r' || c == 'h') {
                float v = a.amount;
                if (c == 'r') {
                    auto &b = state(id + 9000, 1);
                    float mx = sat((ImGui::GetMousePos().x - x - 10) / 284);
                    if (click(x + 10, y + 24, 284, 25))
                        held = std::abs(v - mx) < std::abs(b.amount - mx) ? id : id + 9000;
                    if (held == id)
                        v = a.amount = std::min(b.amount, mx);
                    if (held == id + 9000)
                        b.amount = std::max(v, mx);
                    txt(x + 10, y + 6, r[1], 14, dim);
                    txt(x + 294, y + 6, "[ " + number(v * 1000) + ", " + number(b.amount * 1000) + " ]", 13,
                        ink, 0, 1);
                    box(x + 10, y + 32, 284, 5, rgb(0x282731));
                    box(x + 10 + 284 * v, y + 32, (b.amount - v) * 284, 5, accent);
                    for (float q : {v, b.amount})
                        box(x + 8 + 284 * q, y + 29, 5, 11, white, 1);
                } else if (c == 's') {
                    v = range(id, x + 10, y + 22, 284, 27, v);
                    txt(x + 10, y + 7, r[1], 14, dim);
                    txt(x + 294, y + 7, number(std::stof(r[3]) * v), 13, ink, 0, 1);
                    rail(x + 10, y + 34, 284, v, 5, 5, rgb(0x24232b), accent, white, true);
                } else {
                    toggle(id + 6000, x + 6, y, 273, 27, true);
                    check(id + 6000, x + 10, y + 13, 16, rgb(0x24232a), accent, well, 2);
                    txt(x + 36, y + 6, r[1], 14, ink);
                    v = range(id, x + 10, y + 25, 284, 20, v);
                    spectrum(x + 10, y + 32, 284, 5);
                    box(x + 8 + 284 * v, y + 29, 5, 10, white, 1);
                    if (held == id)
                        accent = hsv(v, .56f, 1);
                }
                y += 50;
            } else if (c == 'm' || c == 'd') {
                txt(x + 10, y + 14, r[1], 14, dim);
                if (r[1] == "Weapon modifiers")
                    gear(id + 3000, x + 127, y + 21, 12, dim);
                box(x + 200, y + 11, 94, 22, rgb(0x22212a), 2);
                auto label = select(id, x + 200, y + 11, 94, 22, r[2], c == 'm');
                clip(x + 202, y + 11, 77, 22);
                txt(x + 208, y + 16, label, 12, ink);
                pop();
                arrow(x + 284, y + 22, dim, .7f);
                y += 44;
            } else {
                toggle(id, x + 6, y + 1, 258, 34, c == '+');
                check(id, x + 10, y + 18, 16, rgb(0x232229), accent, well, 2);
                txt(x + 36, y + 10, r[1], 14.f, mix(dim, ink, a.active + .5f * a.over));
                if (r.size() > 2) {
                    if (r[2] == "key")
                        gear(id + 3000, x + 287, y + 18, 12, dim);
                    else
                        pick(id + 3000, x + 280, y + 11, rgb(std::stoul(r[2], nullptr, 16)), 14);
                }
                y += 36;
            }
            line(x + 10, y, x + 294, y, fade(ink, .055f));
        }
        return y + offset + 16;
    };
    if (tab == 0) {
        if (!state(9900).on) {
            state(1001).mask = 3;
            values[9900].on = true;
        }
        float y = group(0, 16, 109,
                        "m:Weapon modifiers:No spread|No recoil|Fast reload|Instant hit;m:Inventory "
                        "modifiers:No restrictions|Quick use|Move;+:Silent loot;+:Loot trough walls:key");
        y = group(1, 16, y,
                  "+:Desync;h:Desync custom color:.6;-:Lag switch;+:Extended lean:key;s:Extended lean "
                  "value:.38:100");
        group(2, 16, y, "+:No effects;+:No visor;+:Thermal visor;-:Night vision");
        y = group(3, 336, 109,
                  "+:Speed hack:key;s:Multiplier:.55:200;s:Delay:0:100;-:Sprint:key;+:Air stuck;d:Target "
                  "selection:Nearest|Lowest|Distance");
        group(4, 336, y,
              "+:Perfect physical state;-:Bunny hope;+:Infinity stamina & no fatique:key;+:No "
              "weight;s:Penetration chance:.45:100");
    } else if (tab == 1 || tab == 2) {
        float y = group(
            0, 16, 109,
            "h:Enable ESP:.6;r:Render distance:.704;d:Ignored quests:Import|None;m:Ignored objects "
            "modifiers:Visit place|Open chest|Use;+:Show quest zones:0800ff;+:Ignore necessary items:00ff00");
        group(1, 16, y,
              "h:Light source:.55;-:Sun ambient changer;+:Weather controller:key;s:Clouds "
              "density:0:100;+:Night mode");
        y = group(2, 336, 109,
                  "+:Show bullet tracer;s:Thickness:.21:100;+:Show weapon info;-:Show crosshair;+:Hit "
                  "sounds;s:Volume:.3:100;+:Headshot sound");
        group(3, 336, y, "+:Time changer;-:Show condition;s:Fog:.81:100;+:Show stationary weapons");
    } else if (tab == 4 || tab == 5) {
        box(16, 109, 623, 56, surface, 3);
        input(403, 34, 119, 370, 36, search, "Search", 14, dim, accent);
        if (button(65, 449, 120, 81, 34, "Save", well, accent, 4))
            save();
        if (button(66, 542, 120, 81, 34, "Load", well, accent, 4))
            restore();
        for (int j = 0; j < 6; j++) {
            S s = (tab == 4 ? "Default profile  " : "Local script  ") + number(j + 1);
            if (*search && s.find(search) == S::npos)
                continue;
            if (button(80 + j, 16, 182 + j * 57, 623, 48, s, surface, mix(surface, accent, .2f), 4))
                toast("Selected " + s);
        }
    } else {
        group(0, 16, 109,
              "+:Enable overlay;+:Watermark;+:Display FPS;-:Show keybinds;h:Accent color:.61;s:Menu "
              "opacity:.95:100");
        group(
            1, 336, 109,
            "+:Notifications:key;s:Duration:.33:9;-:Compact mode;d:Position:Top right|Top left|Bottom right");
    }
    pop();
    reveal(begin, 0, 18);
    bar(tab, 654, 110, 497, limit, accent, 5);
    tint(base, amount, 0, -12 * (1 - amount));
}
} // namespace studio
