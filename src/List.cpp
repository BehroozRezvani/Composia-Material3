#include "Drawing.hpp"
#include "Motion.hpp"
#include "Rows.hpp"
#include <winrt/Windows.UI.ViewManagement.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace composia::material3 {
namespace detail {

bool auto_hide_scrollbars() noexcept {
    try { return winrt::Windows::UI::ViewManagement::UISettings{}.AutoHideScrollBars(); }
    catch (const winrt::hresult_error&) { return true; }
}

namespace {
constexpr float rowMargin = 16, checkWidth = 24, treeWidth = 20;
constexpr float shortcutShare = .45f, shortcutGap = 8;

float level_indent(const controls::Items& items, std::size_t index) {
    return items.level ? 16 * static_cast<float>(items.level(index)) : 0;
}

struct Row {
    Label label, shortcut;
    controls::List::Index index;
    Transition selection;
};

std::pair<Rect, float> row_shape(layout::Size size, bool list) {
    return {{4, 2, size.width - 8, size.height - 4}, list ? std::min(16.f, size.height / 2) : 4};
}

void chevron(Paint p, float x, float y, bool expanded, Brush ink) {
    auto* dc = p.draw.context().get();
    if (expanded) {
        dc->DrawLine({x - 4, y - 2}, {x, y + 2}, ink, 1.3f);
        dc->DrawLine({x, y + 2}, {x + 4, y - 2}, ink, 1.3f);
    } else {
        dc->DrawLine({x - 2, y - 4}, {x + 2, y}, ink, 1.3f);
        dc->DrawLine({x + 2, y}, {x - 2, y + 4}, ink, 1.3f);
    }
}
}

layout::Size measure_menu(const controls::List& list, float fontSize) {
    // The menu can be repopulated between openings. Only measure text the theme draws.
    const auto& items = list.items();
    Label label;
    layout::Size result{0, std::ceil(48 * fontSize / 16)};
    for (std::size_t i = 0; i < items.count; ++i) {
        if (items.separator && items.separator(i)) { continue; }
        const auto text = label.measure(items.label(i), fontSize);
        float width = text.width;
        float height = text.height;
        if (items.accelerator) {
            if (const auto key = items.accelerator(i); !key.empty()) {
                const auto shortcut = label.measure(key, fontSize);
                // The shortcut gets at most this fraction of the text area.
                width = std::max(width + shortcutGap + shortcut.width, std::ceil(shortcut.width / shortcutShare));
                height = std::max(height, shortcut.height);
            }
        }
        if (items.level || items.expanded) { width += treeWidth + level_indent(items, i); }
        result.width = std::max(result.width, width);
        result.height = std::max(result.height, height + 8);
    }
    result.width += 2 * rowMargin + (items.checked ? checkWidth : 0);
    return result;
}

// Each controller owns its list. Keep at most 32 shaped labels, independent
// of model size. A popup starts with its current selection on every open.
RowPainters rows(const controls::List& list, const Theme& theme, controls::List* view) {
    auto focus = [isList = view != nullptr, colors = theme.colors(), contrast = theme.high_contrast()]
        (ScopedSurfaceDraw& draw, std::size_t, std::wstring_view, layout::Size size, State s, const StyleTokens& t) {
        if (!s.focusVisible) { return; }
        const auto [r, radius] = row_shape(size, isList);
        Paint{draw, t, s, colors, contrast}.focus(r, radius);
    };
    auto row = [&list, view, colors = theme.colors(), contrast = theme.high_contrast(),
                motion = Motion{view && theme.animations()}, damage = std::shared_ptr<Rect>{},
                cache = std::array<Row, 32>{}]
        (ScopedSurfaceDraw& draw, std::size_t i, std::wstring_view text, layout::Size size, State s, const StyleTokens& t) mutable {
        const Paint p{draw, t, s, colors, contrast};
        auto& row = cache[i % cache.size()];
        if (row.index != i || !row.label.matches(text)) {
            row.index = i;
            row.selection = {};
        }
        const bool menu = list.role() == controls::ListRole::menu;
        const bool selected = s.selected && !menu;
        const bool hot = !s.disabled && (s.hovered || s.pressed || s.selected);
        auto frame = motion.frame();
        const float amount = row.selection.to(frame, selected && !s.disabled ? 1.f : 0.f);
        const float y = size.height / 2;
        const auto [r, radius] = row_shape(size, view != nullptr);
        if (contrast && hot) { p.fill(r, radius, p.brush(t.accent)); }
        if (!contrast) {
            if (amount > 0) { p.fill(r, radius, p.brush(colors.secondaryContainer, amount)); }
            if (s.selected && menu) { p.fill(r, radius, p.brush(t.foreground, .08f)); }
            p.layer(r, radius, t.foreground);
        }
        if (frame.moving && view) {
            // Selection changes can animate several rows in the same paint.
            // Coalesce their extents before the renderer's single timer fires.
            if (!damage) { damage = std::make_shared<Rect>(); }
            const auto box = list.row_bounds(i);
            // A large document's single-precision row top can round either way.
            // Cover its rounding interval before invalidating in viewport DIPs.
            const float slack = box.y - std::nextafter(box.y, 0.f);
            const float top = static_cast<float>(box.y - list.scroll_offset()) - slack;
            const float height = size.height + 2 * slack;
            if (damage->height == 0) {
                *damage = {0, top, size.width, height};
            } else {
                const float bottom = std::max(damage->y + damage->height, top + height);
                damage->y = std::min(damage->y, top);
                damage->height = bottom - damage->y;
                damage->width = std::max(damage->width, size.width);
            }
            motion.request([view, damage] { view->invalidate(std::exchange(*damage, Rect{})); });
        }
        const auto ink = contrast ? p.text(hot) : selected && !s.disabled ? p.brush(colors.onSecondaryContainer) : p.text();
        const auto& items = list.items();
        float left = rowMargin;
        if (items.level || items.expanded) {
            left += level_indent(items, i);
            if (items.expanded) {
                if (auto open = items.expanded(i)) { chevron(p, left + 4, y, *open, ink); }
            }
            left += treeWidth;
        }
        if (items.checked) {
            if (s.checked) {
                draw.context()->DrawLine({left, y}, {left + 4, y + 4}, ink, 1.5f);
                draw.context()->DrawLine({left + 3, y + 4}, {left + 11, y - 4}, ink, 1.5f);
            }
            left += checkWidth;
        }
        float right = size.width - rowMargin;
        const float textHeight = size.height;
        if (items.accelerator) {
            const auto key = items.accelerator(i);
            if (!key.empty()) {
                const float width = std::max(0.f, (right - left) * shortcutShare);
                row.shortcut.paint(draw, key, t.fontSize, {right - width, 0, width, textHeight},
                                   contrast || s.disabled ? ink : p.brush(colors.onSurfaceVariant), DWRITE_TEXT_ALIGNMENT_TRAILING);
                right -= std::min(width, std::ceil(row.shortcut.width())) + shortcutGap;
            }
        }
        row.label.paint(draw, text, t.fontSize, {left, 0, right - left, textHeight}, ink);
    };
    return {std::move(row), std::move(focus)};
}
}

namespace {
// Older 0.4 SDKs can only paint above children through the scrollbar.
void set_focus_renderer(auto& view, controls::Control::Renderer paint) {
    if constexpr (requires { view.set_overlay_renderer({}); }) {
        view.set_renderer({});
        view.set_overlay_renderer(std::move(paint));
    } else {
        view.set_renderer(std::move(paint));
    }
}
}

void Theme::apply(controls::ScrollView& view) const {
    auto tokens = tokens_;
    if (contrast_) {
        tokens.background = colors_.surface;
        tokens.foreground = colors_.onSurface;
    }
    view.set_tokens(tokens);
    const auto showFocus = [](const controls::ScrollView& view, controls::State s) {
        const auto* list = dynamic_cast<const controls::List*>(&view);
        return s.focusVisible && (!list || !list->current());
    };
    set_focus_renderer(view, [colors = colors_, contrast = contrast_, showFocus, &owner = view, outlined = false]
        (ScopedSurfaceDraw& draw, const controls::Control& c, controls::State s, const controls::StyleTokens& t) mutable {
        const auto& view = static_cast<const controls::ScrollView&>(c);
        const bool show = showFocus(view, s);
        // Moving focus onto a heading can invalidate just that one row.
        if (outlined && !show) { owner.invalidate(); }
        outlined = show;
        if (show && (!view.scrollbar() || view.scroll_limit() == 0)) {
            detail::Paint{draw, t, s, colors, contrast}.focus(detail::bounds(c));
        }
    });
    view.set_scrollbar_renderer([&owner = view, colors = colors_, contrast = contrast_, showFocus,
                                 autoHide = detail::auto_hide_scrollbars(),
                                 motion = detail::Motion{animations_ && !contrast_},
                                 width = detail::Transition{}, opacity = detail::Transition{},
                                 offset = std::optional<double>{}, wasActive = false, lastActive = detail::Time{}]
        (ScopedSurfaceDraw& draw, const controls::ScrollView& view, const controls::ScrollView::Scrollbar& bar,
         const controls::StyleTokens& t) mutable {
        const detail::Paint p{draw, t, view.state(), colors, contrast};
        auto frame = motion.frame();
        const bool wide = bar.hovered || bar.dragging;
        const bool vertical = bar.track.height > bar.track.width;
        const bool active = wide || view.hovered();
        // Start the hold when the pointer leaves, even after a long idle hover.
        if (wasActive || (offset && *offset != view.scroll_offset())) { lastActive = frame.now; }
        wasActive = active;
        offset = view.scroll_offset();
        const float hold = 900 - detail::milliseconds(frame.now, lastActive);
        const float alpha = opacity.to(frame, !autoHide || active || hold > 0 || !frame.enabled ? 1.f : 0.f);
        const float expand = width.to(frame, wide ? 1.f : 0.f);
        const float thickness = 2 + 4 * expand;
        const auto resize = [&](layout::Rect r) {
            // Grow toward the content and leave the pointer target to ScrollView.
            if (vertical) { r.x += r.width - thickness; r.width = thickness; }
            else { r.y += r.height - thickness; r.height = thickness; }
            return r;
        };
        if (frame.moving || (autoHide && frame.enabled && !active && hold > 0)) {
            motion.request([&owner, vertical] {
                const auto b = owner.bounds();
                owner.invalidate(vertical ? layout::Rect{b.width - 9, 0, 9, b.height}
                                          : layout::Rect{0, b.height - 9, b.width, 9});
            }, frame.moving ? 16 : static_cast<int>(std::ceil(hold)));
        }
        // Paint the cue under the thumb so it still shows the scroll position.
        if (showFocus(view, p.state)) { p.focus(detail::bounds(view)); }
        if (alpha <= 0) { return; }
        if (expand > 0) {
            p.fill(resize(bar.track), thickness / 2, contrast ? p.brush(t.background) : p.brush(colors.onSurface, .04f * alpha * expand));
        }
        const auto ink = contrast ? p.text() : p.state.disabled ? p.brush(t.disabled, alpha)
                                                              : p.brush(colors.onSurface, (bar.dragging ? .8f : .48f) * alpha);
        p.fill(resize(bar.thumb), thickness / 2, ink);
    });
}

void Theme::apply(controls::List& list) const {
    apply(static_cast<controls::ScrollView&>(list));
    auto tokens = list.tokens();
    tokens.fontSize *= 8.f / 7;
    list.set_tokens(tokens);
    detail::set_rows(list, detail::rows(list, *this, &list));
    list.set_separator_renderer([colors = colors_, contrast = contrast_]
        (ScopedSurfaceDraw& draw, std::size_t, layout::Size size, const controls::StyleTokens& t) {
        const detail::Paint p{draw, t, {}, colors, contrast};
        p.fill({16, std::floor(size.height / 2), size.width - 32, 1}, 0, p.brush(colors.outlineVariant));
    });
}

} // namespace composia::material3
