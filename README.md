# Composia Material 3

A [Material Design 3](https://m3.material.io/) theme for
[Composia](https://github.com/BehroozRezvani/Composia) on Windows. The controls
use Direct2D and DirectWrite. Text uses Roboto when installed and Segoe UI otherwise.

## Installation

Use the current Composia `main` branch with `Composia::Controls` enabled.
Place this repository in `vendor/Composia-Material3` and add these lines after
your Composia setup and executable declaration.

```cmake
add_subdirectory(vendor/Composia-Material3)
target_link_libraries(my_app PRIVATE Composia::Material3)
```

For an installed package, replace `add_subdirectory` with
`find_package(ComposiaMaterial3 CONFIG REQUIRED)`.

## Usage

Apply the theme to an `ElementWindow` before showing it. Set individual styles
afterwards. Keep the connection alive to follow Windows appearance changes.

```cpp
#include <composia/Material3.hpp>

namespace md = composia::material3;

auto style = [&](const composia::Appearance& appearance) {
    md::Theme theme{appearance};
    theme.apply(window);
    theme.apply(*save, md::ButtonStyle::filled);
    theme.apply(*sync, md::ToggleStyle::toggleSwitch);
};
style(app.appearance());
auto follow = app.on_appearance_changed(style);
```

Use `theme.apply_tree(*panel)` for a subtree. Apply the theme directly to new
controls, context menus and suggestion controllers. Pass a [color scheme](include/composia/Material3.hpp)
as the second argument to `Theme` to customize the default purple palette.
Windows contrast colors take priority.

## Gallery

With Composia, WIL and C++/WinRT on your CMake search path, run these commands
in an x64 Visual Studio developer shell.

```powershell
cmake -S . -B out/build -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release
cmake --build out/build
ctest --test-dir out/build --output-on-failure
./out/build/material3-gallery.exe
```

The [gallery](gallery/main.cpp) includes light and dark modes, editable text,
a virtualized list and progress indicators. Select **Busy** for indeterminate progress.
The optional `COMPOSIA_MATERIAL3_DESKTOP_TESTS` tests open windows on the desktop.

[MIT License](LICENSE)
