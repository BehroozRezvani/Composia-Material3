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
    // Reserve the state layer without overriding an application's preferred length.
    slider.set_label_measure([](std::wstring_view) { return layout::Size{40, 40}; });
    slider.set_renderer([&slider, vertical = slider.axis() == layout::Axis::vertical, colors = colors_, contrast = contrast_,
                         motion = Motion{animations_}, halo = Transition{}]
        (ScopedSurfaceDraw& draw, const controls::Control& c, State s, const StyleTokens& t) mutable {
        const Paint p{draw, t, s, colors, contrast};
        const auto r = bounds(c);
        const auto& range = std::get<ElementAccessibility::RangeValue>(c.accessibility()->value);
        const double span = range.maximum - range.minimum;
        const float value = span > 0 ? static_cast<float>((range.value - range.minimum) / span) : 0;
        const float length = vertical ? r.height : r.width;
        const float center = (vertical ? r.width : r.height) / 2;
        const float radius = std::min({10.f, length / 2, center});
        const float at = std::clamp((vertical ? 1 - value : value) * length, radius, length - radius);
        p.fill(along(vertical, 0, center, length, 4), 2, p.brush(contrast ? colors.outline : colors.surfaceContainerHighest));
        p.fill(along(vertical, vertical ? at : 0, center, vertical ? length - at : at, 4), 2, p.accent());
        auto frame = motion.frame();
        const float alpha = halo.to(frame, s.disabled || contrast ? 0.f :
            s.pressed || s.focusVisible ? .10f : s.hovered ? .08f : 0.f);
        // Keep the thumb under the pointer. Near an end only the halo shrinks.
        const float reach = std::min({20.f, at, length - at, center});
        if (alpha > 0) {
            p.fill(along(vertical, at - reach, center, reach * 2, reach * 2), reach, p.brush(t.accent, alpha));
        }
        if (frame.moving) {
            motion.request([&slider, vertical, at, center] {
                slider.invalidate(along(vertical, at - 20, center, 40, 40));
            });
        }
        p.fill(along(vertical, at - radius, center, radius * 2, radius * 2), radius, p.accent());
        if (alpha > 0 && reach <= radius) {
            p.fill(along(vertical, at - radius, center, radius * 2, radius * 2), radius,
                   p.brush(t.accentForeground, alpha));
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
