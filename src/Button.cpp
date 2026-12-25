#include "Drawing.hpp"
#include "Motion.hpp"
#include <cmath>

namespace composia::material3 {
namespace {
using namespace detail;

// Pressable exposes keyboard and pointer presses through the same state.
// A centered ripple stays inside the pill for either input source.
struct Ripple {
    Motion motion;
    Transition opacity;
    Time start{};
    bool down{};

    void paint(const Paint& p, Rect box, std::uint32_t ink, controls::Button& button) {
        auto f = motion.frame();
        if (!f.enabled || p.contrast || p.state.disabled) {
            opacity = {};
            down = false;
            return;
        }
        if (p.state.pressed && !down) { start = f.now; }
        down = p.state.pressed;
        const float alpha = opacity.to(f, down ? .12f : 0.f, down ? faster : fast);
        const float sweep = ease(milliseconds(f.now, start) / normal);
        if (alpha > 0 && box.width > 0 && box.height > 0) {
            auto* dc = p.draw.context().get();
            const float radius = box.height / 2;
            const float reach = std::hypot(box.width, box.height) * sweep / 2;
            wil::com_ptr<ID2D1Factory> factory;
            dc->GetFactory(factory.put());
            wil::com_ptr<ID2D1RoundedRectangleGeometry> clip;
            THROW_IF_FAILED(factory->CreateRoundedRectangleGeometry(
                {{box.x, box.y, box.x + box.width, box.y + box.height}, radius, radius}, clip.put()));
            dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), clip.get()), nullptr);
            const auto pop = wil::scope_exit([dc] { dc->PopLayer(); });
            dc->FillEllipse({{box.width / 2, box.y + radius}, reach, reach}, p.brush(ink, alpha));
        }
        if (f.moving || (down && sweep < 1)) { motion.request([&button] { button.invalidate(); }); }
    }
};
}

void Theme::apply(controls::Button& button, ButtonStyle style) const {
    button.set_tokens(tokens_);
    const float inset = style == ButtonStyle::text ? 12.f : 24.f;
    auto label = detail::Label::attach(button, tokens_.fontSize, 2 * inset, 40, DWRITE_TEXT_ALIGNMENT_CENTER);
    button.set_renderer([&button, style, inset, colors = colors_, contrast = contrast_, label,
                         ripple = Ripple{Motion{animations_}, {}}]
        (ScopedSurfaceDraw& draw, const controls::Control& c, controls::State s, const controls::StyleTokens& t) mutable {
        const detail::Paint p{draw, t, s, colors, contrast};
        const auto r = detail::bounds(c);
        const float radius = r.height / 2;
        const bool solid = style == ButtonStyle::filled || style == ButtonStyle::tonal;
        const bool elevated = style == ButtonStyle::elevated;
        auto ink = t.accent;
        if (contrast) {
            const bool hot = !s.disabled && (solid || s.hovered || s.pressed);
            p.fill(r, radius, p.brush(hot ? t.accent : t.background));
            ink = hot ? t.accentForeground : t.foreground;
            p.outline(r, radius, p.brush(s.disabled ? t.disabled : ink));
        } else if (s.disabled) {
            if (solid || elevated) { p.fill(r, radius, p.brush(t.foreground, .12f)); }
        } else if (style == ButtonStyle::filled) {
            p.fill(r, radius, p.brush(t.accent));
            ink = t.accentForeground;
        } else if (style == ButtonStyle::tonal) {
            p.fill(r, radius, p.brush(colors.secondaryContainer));
            ink = colors.onSecondaryContainer;
        } else if (elevated) {
            p.fill(r, radius, p.brush(0, .18f));
            p.fill({0, 0, r.width, r.height - 1}, radius, p.brush(colors.surfaceContainerLow));
        }
        if (!contrast && style == ButtonStyle::outlined) {
            p.outline(r, radius, s.disabled ? p.brush(t.foreground, .12f) : p.brush(t.border));
        }
        p.layer(r, radius, ink);
        ripple.paint(p, r, ink, button);
        label->paint(draw, c.name(), t.fontSize, {inset, 0, r.width - 2 * inset, r.height},
                     p.brush(s.disabled ? t.disabled : ink), DWRITE_TEXT_ALIGNMENT_CENTER);
        p.focus(r, radius);
    });
}

} // namespace composia::material3
