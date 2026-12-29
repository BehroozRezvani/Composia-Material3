#include "Drawing.hpp"
#include "Motion.hpp"
#include "Rows.hpp"
#include <composia/Picker.hpp>
#include <dwmapi.h>
#include <cmath>
#include <numbers>
#include <utility>

namespace composia::material3 {
namespace {
using namespace detail;

StyleTokens menu_tokens(const Theme& theme) {
    auto t = theme.tokens();
    t.background = theme.colors().surfaceContainer;
    t.foreground = theme.colors().onSurface;
    t.border = theme.colors().outlineVariant;
    t.fontSize *= 8.f / 7;
    return t;
}

// SDKs before separate vertical padding only support in-list margins.
void menu_padding(auto& popup) {
    if constexpr (requires { popup.set_vertical_padding(8.f); }) {
        popup.set_vertical_padding(8);
    } else if constexpr (requires { popup.verticalPadding; }) {
        popup.verticalPadding = 8;
    }
}

void arrow(const Paint& p, float x, float y, float turn, Brush ink) {
    const float angle = std::numbers::pi_v<float> * turn;
    const float dx = std::cos(angle), dy = std::sin(angle);
    auto point = [&](float u, float v) {
        return D2D1_POINT_2F{x + u * dx - v * dy, y + u * dy + v * dx};
    };
    auto* dc = p.draw.context().get();
    wil::com_ptr<ID2D1Factory> factory;
    dc->GetFactory(factory.put());
    wil::com_ptr<ID2D1PathGeometry> triangle;
    THROW_IF_FAILED(factory->CreatePathGeometry(triangle.put()));
    wil::com_ptr<ID2D1GeometrySink> sink;
    THROW_IF_FAILED(triangle->Open(sink.put()));
    sink->BeginFigure(point(-5, -2.5f), D2D1_FIGURE_BEGIN_FILLED);
    sink->AddLine(point(5, -2.5f));
    sink->AddLine(point(0, 2.5f));
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    THROW_IF_FAILED(sink->Close());
    dc->FillGeometry(triangle.get(), ink);
}
}

void Theme::apply(controls::Picker& picker) const {
    const bool menu = picker.popup().role() == controls::ListRole::menu;
    picker.set_tokens(tokens_);
    auto value = menu ? Label::attach(picker, tokens_.fontSize, 56, 40) : std::make_shared<Label>();
    if (!menu) {
        picker.set_label_measure([scale = tokens_.fontSize / 14](std::wstring_view) {
            return layout::Size{112 * scale, 64 * scale};
        });
    }
    picker.set_renderer([&picker, menu, colors = colors_, contrast = contrast_, caption = Label{}, value,
                         motion = Motion{animations_}, angle = Transition{}]
        (ScopedSurfaceDraw& draw, const controls::Control& c, State s, const StyleTokens& t) mutable {
        const auto r = bounds(c);
        const bool expanded = picker.expanded();
        s.focused |= expanded;
        const Paint p{draw, t, s, colors, contrast};
        const auto name = c.name();
        const float top = !menu && !name.empty() ? caption_inset(t) : 0;
        const bool highlighted = menu && contrast && !s.disabled && (s.hovered || s.pressed || expanded);
        if (menu && contrast) {
            p.fill(r, r.height / 2, p.brush(highlighted ? t.accent : t.background));
            p.outline(r, r.height / 2, p.text(highlighted));
        } else if (menu) {
            p.fill(r, r.height / 2, p.brush(colors.surfaceContainerHigh));
            p.layer(r, r.height / 2, t.foreground);
        } else {
            outlined_field(p, {0, top, r.width, r.height - top}, caption,
                           picker.selected() ? name : std::wstring_view{});
        }
        const auto text = !menu && picker.selected() ? picker.selected_text() : name;
        value->paint(draw, text, menu ? t.fontSize : t.fontSize * 8 / 7,
                    {16, top, r.width - 56, r.height - top}, p.text(highlighted));
        auto frame = motion.frame();
        const float turn = angle.to(frame, expanded ? 1.f : 0.f);
        arrow(p, r.width - 24, (top + r.height) / 2, turn,
              s.disabled || contrast ? p.text(highlighted) : p.brush(s.focused ? t.accent : colors.onSurfaceVariant));
        if (frame.moving) {
            motion.request([&picker] {
                const auto b = picker.bounds();
                picker.invalidate({b.width - 36, 0, 24, b.height});
            });
        }
        if (menu) { p.focus(r, r.height / 2); }
        else if (contrast) { p.focus(r); }
    });
    const auto t = menu_tokens(*this);
    picker.set_popup_tokens(t);
    picker.set_popup_renderer({});
    set_rows(picker, rows(picker.popup(), *this));
    controls::Picker::PopupPresentation style{
        .minimumRowHeight = 48 * tokens_.fontSize / 14,
        .paintHost = [t, colors = colors_, contrast = contrast_](ScopedSurfaceDraw& draw, layout::Size size) {
            const Paint p{draw, t, {}, colors, contrast};
            Rect r{0, 0, size.width, size.height};
            p.fill(r, 4, p.brush(t.background));
            p.outline(r, 4, p.brush(t.border));
        },
        .prepareWindow = [t, animate = animations_](PopupWindow& window) {
            window.set_background(t.background);
            (void)window.set_backdrop(Window::Backdrop::none);
            const auto corners = DWMWCP_ROUNDSMALL;
            (void)DwmSetWindowAttribute(window.hwnd(), DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof(corners));
            const COLORREF border = RGB(t.border >> 16, t.border >> 8, t.border);
            (void)DwmSetWindowAttribute(window.hwnd(), DWMWA_BORDER_COLOR, &border, sizeof(border));
            auto& target = window.composition_target();
            const auto& canvas = target.canvas();
            canvas.StopAnimation(L"Opacity");
            canvas.Opacity(1);
            // The window can reopen with different colors and motion preferences.
            const auto red = static_cast<std::uint8_t>(t.background >> 16);
            const auto green = static_cast<std::uint8_t>(t.background >> 8);
            const auto blue = static_cast<std::uint8_t>(t.background);
            window.set_dark(.2126 * red + .7152 * green + .0722 * blue <= 127.5);
            if (animate || target.root().Parent()) { target.set_background({255, red, green, blue}); }
            if (animate) {
                auto fade = canvas.Compositor().CreateScalarKeyFrameAnimation();
                fade.InsertKeyFrame(0, 0);
                fade.InsertKeyFrame(1, 1);
                fade.Duration(std::chrono::milliseconds{fast});
                canvas.StartAnimation(L"Opacity", fade);
            }
        }
    };
    menu_padding(style);
    picker.set_popup_presentation(std::move(style));
}

void Theme::apply(controls::ContextMenu& menu) const {
    const auto palette = menu_tokens(*this);
    menu.set_tokens(palette);
    []([[maybe_unused]] auto& target, [[maybe_unused]] float fontSize) {
        if constexpr (requires { target.set_measure({}); }) {
            target.set_measure([fontSize](const controls::List& list) { return measure_menu(list, fontSize); });
        }
    }(menu, palette.fontSize);
    menu_padding(menu);
    set_rows(menu, rows(menu.list(), *this));
}

void Theme::apply(controls::AutoSuggest& suggestions) const {
    suggestions.set_tokens(menu_tokens(*this));
    menu_padding(suggestions);
    set_rows(suggestions, rows(suggestions.popup(), *this));
}

} // namespace composia::material3
