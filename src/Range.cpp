#include "Drawing.hpp"
#include "Motion.hpp"
#include <composia/ElementAccessibility.hpp>
#include <algorithm>

namespace composia::material3 {
namespace {
using namespace detail;

Rect along(bool vertical, float start, float center, float length, float thickness) {
    return vertical ? Rect{center - thickness / 2, start, thickness, length}
                    : Rect{start, center - thickness / 2, length, thickness};
}
}

void Theme::apply(controls::Slider& slider) const {
    slider.set_tokens(tokens_);
    // A 44 DIP handle in a 48 DIP target, independent of the track length.
    slider.set_label_measure([](std::wstring_view) { return layout::Size{48, 48}; });
    slider.set_renderer([&slider, vertical = slider.axis() == layout::Axis::vertical, colors = colors_, contrast = contrast_,
                         motion = Motion{animations_}, grip = Transition{}]
        (ScopedSurfaceDraw& draw, const controls::Control& c, State s, const StyleTokens& t) mutable {
        const Paint p{draw, t, s, colors, contrast};
        const auto r = bounds(c);
        const auto& range = std::get<ElementAccessibility::RangeValue>(c.accessibility()->value);
        const double span = range.maximum - range.minimum;
        const float value = span > 0 ? static_cast<float>((range.value - range.minimum) / span) : 0;
        const float length = vertical ? r.height : r.width;
        const float center = (vertical ? r.width : r.height) / 2;
        auto frame = motion.frame();
        const bool held = !s.disabled && (s.pressed || s.focusVisible);
        const float width = std::min(length, grip.to(frame, held ? 2.f : 4.f, faster));
        const float height = std::min(44.f, 2 * center);
        const float at = std::clamp((vertical ? 1 - value : value) * length, width / 2, length - width / 2);
        const float gap = width / 2 + 6;
        const float track = std::min(16.f, 2 * center);
        // The ends facing the handle are less rounded than the outside ends.
        const auto segment = [&](bool first, float extent) {
            if (extent <= 0) { return; }
            const bool active = first != vertical;
            const auto ink = active ? p.accent() :
                p.brush(contrast ? colors.outline : s.disabled ? colors.surfaceContainerHighest : colors.secondaryContainer);
            const float start = first ? 0 : length - extent;
            const float radius = std::min(track, extent) / 2;
            p.fill(along(vertical, start, center, extent, track), radius, ink);
            p.fill(along(vertical, first ? radius : start, center, extent - radius, track), 2, ink);
            if (!active && extent >= track && track >= 4) {
                const float stop = first ? radius : length - radius;
                p.fill(along(vertical, stop - 2, center, 4, 4), 2,
                       p.brush(contrast ? colors.surface : s.disabled ? t.disabled : colors.onSecondaryContainer));
            }
        };
        segment(true, at - gap);
        segment(false, length - at - gap);
        p.fill(along(vertical, at - width / 2, center, width, height), width / 2, p.accent());
        if (frame.moving) {
            motion.request([&slider, vertical, at, center] {
                slider.invalidate(along(vertical, at - 10, center, 20, 48));
            });
        }
        p.focus(r, 16);
    });
}

void Theme::apply(controls::Splitter& splitter) const {
    splitter.set_tokens(tokens_);
    splitter.set_renderer([vertical = splitter.axis() == layout::Axis::horizontal, colors = colors_, contrast = contrast_]
        (ScopedSurfaceDraw& draw, const controls::Control& c, State s, const StyleTokens& t) {
        const Paint p{draw, t, s, colors, contrast};
        const auto r = bounds(c);
        const bool active = !s.disabled && (s.hovered || s.pressed);
        const float center = (vertical ? r.width : r.height) / 2;
        const auto color = active ? p.accent() : s.disabled ? p.text() : p.brush(colors.outlineVariant);
        p.fill(along(vertical, 0, center, vertical ? r.height : r.width, active ? 3 : 1), 1, color);
        p.focus(r);
    });
}

} // namespace composia::material3
