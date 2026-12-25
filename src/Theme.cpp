#include <composia/Material3.hpp>

namespace composia::material3 {

ColorScheme ColorScheme::dark() noexcept {
    return {
        0xd0bcff, 0x381e72, 0x4f378b, 0xeaddff, 0x4a4458, 0xe8def8,
        0x141218, 0xe6e0e9, 0xcac4d0, 0x1d1b20, 0x211f26, 0x2b2930, 0x36343b, 0x938f99, 0x49454f
    };
}

namespace {
std::uint32_t blend(std::uint32_t ink, std::uint32_t base, unsigned percent) {
    const auto channel = [&](int shift) {
        return ((((ink >> shift) & 255) * percent + ((base >> shift) & 255) * (100 - percent) + 50) / 100) << shift;
    };
    return channel(16) | channel(8) | channel(0);
}
}

Theme::Theme(const Appearance& appearance, std::optional<ColorScheme> scheme)
    : colors_(scheme.value_or(appearance.dark ? ColorScheme::dark() : ColorScheme::light())),
      tokens_(controls::StyleTokens::from(appearance)), dark_(appearance.dark),
      contrast_(appearance.highContrast), animations_(appearance.animations) {
    if (contrast_) {
        const auto& c = appearance.colors;
        colors_ = {c.highlight, c.highlightText, c.highlight, c.highlightText, c.highlight, c.highlightText,
                   c.window, c.windowText, c.windowText, c.window, c.window, c.window, c.window,
                   c.windowText, c.windowText};
        return;
    }
    tokens_.background = colors_.surface;
    tokens_.foreground = colors_.onSurface;
    tokens_.accent = tokens_.focus = colors_.primary;
    tokens_.accentForeground = colors_.onPrimary;
    tokens_.border = colors_.outline;
    tokens_.disabled = blend(colors_.onSurface, colors_.surface, 38);
    tokens_.hover = blend(colors_.onSurface, colors_.surface, 8);
    tokens_.pressed = blend(colors_.onSurface, colors_.surface, 10);
    tokens_.padding = 16;
}

} // namespace composia::material3
