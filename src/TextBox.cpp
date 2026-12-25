#include "Drawing.hpp"
#include <composia/TextBox.hpp>
#include <d2d1effects.h>

namespace composia::material3 {
namespace {
COLORREF color(std::uint32_t rgb) {
    return RGB(rgb >> 16, rgb >> 8, rgb);
}

// Rich Edit supplies the glyph coverage, including shaping, scrolling and password masking.
// Recolor its transparent layer without restyling the document during paint.
void disabled_text(ScopedSurfaceDraw& draw, TextBox& editor, std::uint32_t color) {
    auto* dc = draw.context().get();
    wil::com_ptr<ID2D1Effect> ink;
    THROW_IF_FAILED(dc->CreateEffect(CLSID_D2D1Flood, ink.put()));
    THROW_IF_FAILED(ink->SetValue(D2D1_FLOOD_PROP_COLOR, D2D1::ColorF(color)));
    const auto r = editor.bounds();
    dc->PushLayer(D2D1::LayerParameters1({0, 0, r.width, r.height}), nullptr);
    const auto pop = wil::scope_exit([&] { dc->PopLayer(); });
    editor.draw_text(draw);
    dc->DrawImage(ink.get(), D2D1_INTERPOLATION_MODE_LINEAR, D2D1_COMPOSITE_MODE_SOURCE_IN);
}
}

void Theme::apply(TextBox& box) const {
    auto options = box.options();
    options.fontFamily = detail::font_family();
    options.fontSize = tokens_.fontSize * 8 / 7;
    options.padding = 16 + (options.name.empty() ? 0 : detail::caption_inset(tokens_));
    options.foreground = color(tokens_.foreground);
    options.background = color(tokens_.background);
    options.selectionColor = color(tokens_.accent);
    options.selectedTextColor = color(tokens_.accentForeground);
    options.placeholderColor = color(contrast_ ? tokens_.foreground : colors_.onSurfaceVariant);
    box.set_style(options);
    box.set_painter([t = tokens_, colors = colors_, contrast = contrast_, label = detail::Label{}]
        (ScopedSurfaceDraw& draw, TextBox& editor) mutable {
        const auto s = controls::state_of(editor);
        const detail::Paint p{draw, t, s, colors, contrast};
        // Rich Edit uses equal insets for text, caret and hit testing. Reserve
        // the caption strip on all edges so the value stays centered in its frame.
        const float inset = editor.options().name.empty() ? 0 : detail::caption_inset(t);
        const auto b = editor.bounds();
        detail::outlined_field(p, {inset, inset, b.width - 2 * inset, b.height - 2 * inset},
                               label, editor.options().name);
        if (s.disabled) {
            disabled_text(draw, editor, t.disabled);
        } else {
            editor.draw_text(draw);
            editor.draw_caret(draw);
        }
    });
}

} // namespace composia::material3
