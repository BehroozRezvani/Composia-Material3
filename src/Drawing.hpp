#pragma once

#include <composia/Material3.hpp>
#include <composia/ScopedSurfaceDraw.hpp>
#include <composia/TextLayout.hpp>

namespace composia::material3::detail {

using Brush = ID2D1SolidColorBrush*;
using controls::State;
using controls::StyleTokens;
using layout::Rect;

const wchar_t* font_family();

// Each renderer retains only the shaped text. Brushes belong to the current draw.
class Label {
public:
    Label(DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL) : weight_(weight) {}
    [[nodiscard]] bool matches(std::wstring_view text) const noexcept { return text_ == text; }
    [[nodiscard]] float width() const { return layout_ ? layout_->metrics().width : 0; }
    [[nodiscard]] layout::Size measure(std::wstring_view, float fontSize, DWRITE_TEXT_ALIGNMENT = DWRITE_TEXT_ALIGNMENT_LEADING);
    // A pressable shares one shaped label between measurement and painting.
    static std::shared_ptr<Label> attach(controls::Control&, float fontSize, float inset, float minHeight,
                                         DWRITE_TEXT_ALIGNMENT = DWRITE_TEXT_ALIGNMENT_LEADING);
    void measure(IDWriteFactory7*, std::wstring_view, float fontSize, float width, float height);
    void paint(ScopedSurfaceDraw&, std::wstring_view, float fontSize, Rect, Brush,
               DWRITE_TEXT_ALIGNMENT = DWRITE_TEXT_ALIGNMENT_LEADING);
private:
    void prepare(IDWriteFactory7*, std::wstring_view, float, DWRITE_TEXT_ALIGNMENT);
    std::wstring text_;
    float size_{};
    DWRITE_FONT_WEIGHT weight_;
    std::optional<TextLayout> layout_;
};

struct Paint {
    ScopedSurfaceDraw& draw;
    const StyleTokens& t;
    State state;
    const ColorScheme& colors;
    bool contrast;

    Brush brush(std::uint32_t color, float alpha = 1) const { return draw.solid_brush(color, alpha); }
    Brush text(bool accent = false) const;
    Brush accent() const;
    void fill(Rect, float radius, Brush) const;
    void outline(Rect, float radius, Brush, float width = 1) const;
    void focus(Rect, float radius = 4) const;
    void layer(Rect, float radius, std::uint32_t ink) const;
};

float caption_inset(const StyleTokens&);
void outlined_field(const Paint&, Rect, Label&, std::wstring_view caption, float lead = 16);

inline Rect bounds(const Element& element) {
    const auto b = element.bounds();
    return {0, 0, b.width, b.height};
}

} // namespace composia::material3::detail
