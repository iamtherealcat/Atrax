#pragma once
#include <istream>
namespace tests {
using namespace studio;
struct Event {
    float x, y;
    float wheel = 0;
    float dx = 0, dy = 0;
};
inline constexpr Event tour[] = {{27, 215},
                                 {245, 135},
                                 {259, 191},
                                 {58, 49},
                                 {416, 191, 0, 122, 0},
                                 {27, 299},
                                 {119, 335, 0, 91, 0},
                                 {173, 44},
                                 {246, 200, 0, -82, 0},
                                 {298, 330},
                                 {389, 265},
                                 {48, 16},
                                 {273, 44},
                                 {148, 281, -3},
                                 {426, 44},
                                 {102, 44}};
inline constexpr float duration = float(std::size(tour)) * .8f + .55f;
struct Route {
    void step(Screen &, ImGuiIO &io, float t) {
        int i = std::min(int(t / .8f), int(std::size(tour)) - 1);
        float time = t - i * .8f;
        Event e = tour[i], p = tour[std::max(0, i - 1)];
        float k = smooth(time / .37f), u = smooth((time - .45f) / .22f);
        float x = (p.x + p.dx) * (1 - k) + e.x * k + u * e.dx,
              y = (p.y + p.dy) * (1 - k) + e.y * k + u * e.dy;
        io.AddMousePosEvent(x, y - sinf(k * 3.1415926f) * 8);
        io.AddMouseButtonEvent(0, !e.wheel && time >= .43f && time < .7f);
        if (time >= .43f && time < .4465f && e.wheel)
            io.AddMouseWheelEvent(0, e.wheel);
    }
};
inline constexpr int endFrame = int(duration * 60 + .99f);
// Repeat a real press before the first animation finishes. Run only in --input-test.
inline void interrupt(Screen &m, ImGuiIO &io, int frame) {
    constexpr Event target{27, 215};
    if (frame == 0) {
        m.go(0);
        m.secondary(0);
        m.mode = 0;
        m.open = m.popId = -1;
        for (int i = 0; i < 80; i++)
            m.scroll[i] = m.dest[i] = 0;
    }
    io.AddMousePosEvent(target.x, target.y);
    io.AddMouseButtonEvent(0, frame == 25 || frame == 30);
}
inline bool check(const Screen &m, int) {
    return std::isfinite(m.zoom) && m.zoom > 0 && m.tab >= 0 && m.dl->VtxBuffer.Size > 0;
}
inline bool reference(Screen &m, std::istream &f, ImGuiIO &io) {
    float x, y, t, scale, visibility;
    int tab, sub, day;
    unsigned rgb24;
    float observed;
    int switches;
    if (!(f >> t >> x >> y >> tab >> sub >> day >> rgb24 >> scale >> visibility >> observed >> switches))
        return false;
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, false);
    m.go(tab);
    m.secondary(sub);
    m.day = day;
    m.accent = rgb(rgb24);
    m.opacity = visibility;
    if (observed >= 0)
        m.dest[m.tab] = observed * (m.tab == 1 ? 130 : 56);
    if (t > 3 && t < 16) {
        if (m.open < 0)
            m.popup(1001, 1, 216, 142, 115, 114, "No spread|No recoil|Fast reload|Instant hit");
        m.values[1001].mask = t > 9 ? 7 : 3;
    } else
        m.open = -1;

    return true;
}
} // namespace tests
