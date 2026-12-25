# Composia Material 3

A [Material Design 3](https://m3.material.io/) theme for
[Composia](https://github.com/BehroozRezvani/Composia) on Windows. The controls
use Direct2D and DirectWrite. Text uses Roboto when installed and Segoe UI otherwise.

## Installation

Use [Composia's Windows toolchain](https://github.com/BehroozRezvani/Composia#requirements).
CMake needs the `wil` and `cppwinrt` packages. Both are available through vcpkg.

Add this to `CMakeLists.txt` after `project()` and any existing Composia setup.
It tracks `main` for both libraries and reuses `Composia::Controls` if available.

```cmake
include(FetchContent)

if(NOT TARGET Composia::Controls)
    FetchContent_Declare(composia
        GIT_REPOSITORY https://github.com/BehroozRezvani/Composia.git
        GIT_TAG main
        GIT_SUBMODULES "")
    FetchContent_MakeAvailable(composia)
endif()

FetchContent_Declare(composia_material3
    GIT_REPOSITORY https://github.com/BehroozRezvani/Composia-Material3.git
    GIT_TAG main)
FetchContent_MakeAvailable(composia_material3)

add_executable(my_app WIN32 main.cpp ${COMPOSIA_MANIFEST})
target_link_libraries(my_app PRIVATE Composia::Material3)
```

For an existing app, keep your own `add_executable` call and link
`Composia::Material3` after it using your target name. Include `${COMPOSIA_MANIFEST}`
in the target's sources unless you supply an equivalent manifest.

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
