#include "Drawing.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <optional>

namespace composia::material3 {
namespace {
using namespace detail;
enum class Choice { box, track, radio };

std::optional<float> drag_position(const auto& toggle) {
    if constexpr (requires { toggle.drag_position(); }) { return toggle.drag_position(); }
    return {};
}

void switch_drag(auto& toggle, bool enabled) {
    if constexpr (requires { toggle.set_drag_travel(0.f); }) {
        toggle.set_drag_travel(enabled ? 20.f : 0.f);
    }
}

void choice(controls::Control& control, const Theme& theme, Choice kind) {
    const float left = kind == Choice::track ? 68 : 44;
    auto label = Label::attach(control, theme.tokens().fontSize, left + 8, 40);
    control.set_renderer([&control, kind, left, colors = theme.colors(), contrast = theme.high_contrast(), label,
                          motion = Motion{theme.animations()}, check = Transition{}, knob = Transition{}]
        (ScopedSurfaceDraw& draw, const controls::Control& c, State s, const StyleTokens& t) mutable {
        const Paint p{draw, t, s, colors, contrast};
        const auto r = bounds(c);
        const float y = r.height / 2;
        auto f = motion.frame();
        const auto drag = kind == Choice::track ? drag_position(static_cast<const controls::Toggle&>(c)) : std::nullopt;
        if (drag) { check = Transition{*drag}; }
        const float amount = drag ? *drag : check.to(f, s.selected ? 1.f : 0.f, kind == Choice::track ? normal : fast);
        const auto ink = s.disabled ? t.disabled : s.selected ? t.accent : colors.onSurfaceVariant;
        if (kind == Choice::track) {
            const bool on = contrast && drag ? *drag > .5f : s.selected;
            const auto outline = contrast ? colors.outline : t.border;
            const Rect track{4, y - 16, 52, 32};
            if (s.disabled && !contrast) {
                p.fill(track, 16, p.brush(colors.surface));
                p.fill(track, 16, p.brush(on ? colors.onSurface : colors.surfaceContainerHighest, .12f));
                if (!on) { p.outline(track, 16, p.brush(colors.onSurface, .12f), 2); }
            } else {
                if (!s.disabled) { p.fill(track, 16, p.brush(on ? t.accent : colors.surfaceContainerHighest)); }
                if (!on || contrast) {
                    p.outline(track, 16, p.brush(s.disabled ? t.disabled : on ? t.accent : outline), 2);
                }
            }
            const float size = knob.to(f, s.pressed ? 28.f : s.selected ? 24.f : 16.f);
            const float x = std::lerp(20.f, 40.f, amount);
            p.layer({x - 20, y - 20, 40, 40}, 20, on ? t.accent : t.foreground);
            const bool active = s.hovered || s.pressed || s.focusVisible;
            const auto color = s.disabled ? (s.selected && !contrast ? colors.surface : t.disabled) :
                on ? (active && !contrast ? colors.primaryContainer : t.accentForeground) :
                active ? colors.onSurfaceVariant : outline;
            p.fill({x - size / 2, y - size / 2, size, size}, size / 2, p.brush(color));
        } else {
            p.layer({0, y - 20, 40, 40}, 20, ink);
            if (kind == Choice::radio) {
                p.outline({10, y - 10, 20, 20}, 10, p.brush(ink), 2);
                const float radius = 5 * amount;
                p.fill({20 - radius, y - radius, radius * 2, radius * 2}, radius, p.brush(ink));
            } else {
                const Rect box{11, y - 9, 18, 18};
                if (s.selected) { p.fill(box, 2, p.brush(ink)); }
                else { p.outline(box, 2, p.brush(ink), 2); }
                if (amount > 0) {
                    auto mark = p.brush(s.disabled ? colors.surface : s.selected ? t.accentForeground : ink);
                    const float d = amount * 12;
                    const float leg = std::min(d, 4.f);
                    draw.context()->DrawLine({14, y}, {14 + leg, y + leg}, mark, 2);
                    if (d > 4) { draw.context()->DrawLine({17, y + 4}, {17 + d - 4, y + 8 - d}, mark, 2); }
                }
            }
        }
        if (f.moving) {
            motion.request([&control, left] { control.invalidate({0, 0, left, control.bounds().height}); });
        }
        label->paint(draw, c.name(), t.fontSize, {left, 0, r.width - left - 8, r.height},
                     p.brush(s.disabled ? t.disabled : contrast ? colors.onSurface : t.foreground));
        p.focus(r, 12);
    });
}
}

void Theme::apply(controls::Toggle& toggle, ToggleStyle style) const {
    toggle.set_tokens(tokens_);
    switch_drag(toggle, style == ToggleStyle::toggleSwitch);
    choice(toggle, *this, style == ToggleStyle::toggleSwitch ? Choice::track : Choice::box);
}

void Theme::apply(controls::RadioGroup& group) const {
    group.set_tokens(tokens_);
    for (std::size_t i = 0; i < group.children().size(); ++i) {
        choice(group.option(i), *this, Choice::radio);
    }
}

} // namespace composia::material3
