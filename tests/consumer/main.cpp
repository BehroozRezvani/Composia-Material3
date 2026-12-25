#include <composia/Material3.hpp>

int main() {
    composia::controls::Button button{L"Save", [] {}};
    const composia::material3::Theme theme{composia::Appearance{.dark = true}};
    theme.apply(button, composia::material3::ButtonStyle::filled);
    return button.tokens() == theme.tokens() ? 0 : 1;
}
