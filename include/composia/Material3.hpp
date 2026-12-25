#pragma once

#include <composia/Control.hpp>
#include <optional>

namespace composia {
class Text;
}

namespace composia::controls {
class List;
class Picker;
class ContextMenu;
class AutoSuggest;
class Progress;
}

namespace composia::material3 {

// Material color roles in 0xRRGGBB. Start with a scheme and override matching pairs together.
struct ColorScheme {
    std::uint32_t primary{0x6750a4}, onPrimary{0xffffff};
    std::uint32_t primaryContainer{0xeaddff}, onPrimaryContainer{0x21005d};
    std::uint32_t secondaryContainer{0xe8def8}, onSecondaryContainer{0x1d192b};
    std::uint32_t surface{0xfef7ff}, onSurface{0x1d1b20}, onSurfaceVariant{0x49454f};
    std::uint32_t surfaceContainerLow{0xf7f2fa}, surfaceContainer{0xf3edf7};
    std::uint32_t surfaceContainerHigh{0xece6f0}, surfaceContainerHighest{0xe6e0e9};
    std::uint32_t outline{0x79747e}, outlineVariant{0xcac4d0};

    [[nodiscard]] static ColorScheme light() noexcept { return {}; }
    [[nodiscard]] static ColorScheme dark() noexcept;
};

enum class ButtonStyle { filled, tonal, outlined, text, elevated };

enum class ToggleStyle { checkBox, toggleSwitch };

enum class ProgressStyle { bar, ring };

enum class TextStyle { body, label, title, headline };

// A snapshot of the UI thread's appearance. Renderers keep their own values.
// Windows contrast colors take precedence over a supplied scheme.
class Theme {
public:
    explicit Theme(const Appearance& = Appearance::current(), std::optional<ColorScheme> = {});
    [[nodiscard]] const ColorScheme& colors() const noexcept { return colors_; }
    [[nodiscard]] const controls::StyleTokens& tokens() const noexcept { return tokens_; }
    [[nodiscard]] bool dark() const noexcept { return dark_; }
    [[nodiscard]] bool high_contrast() const noexcept { return contrast_; }
    [[nodiscard]] bool animations() const noexcept { return animations_; }

    void apply(controls::Button&, ButtonStyle = ButtonStyle::filled) const;
    void apply(controls::Toggle&, ToggleStyle = ToggleStyle::checkBox) const;
    void apply(controls::RadioGroup&) const;
    void apply(controls::Slider&) const;
    void apply(controls::Splitter&) const;
    void apply(controls::Progress&, ProgressStyle = ProgressStyle::bar) const;
    void apply(TextBox&) const;
    void apply(controls::ScrollView&) const;
    void apply(controls::List&) const;
    void apply(controls::Picker&) const;
    void apply(controls::ContextMenu&) const;
    void apply(controls::AutoSuggest&) const;
    void apply(Text&, TextStyle = TextStyle::body) const;
    // Apply variants after styling the tree. Style newly inserted controls as they are created.
    void apply_tree(Element&) const;
    void apply(ElementWindow&) const;
private:
    ColorScheme colors_;
    controls::StyleTokens tokens_;
    bool dark_, contrast_, animations_;
};

} // namespace composia::material3
