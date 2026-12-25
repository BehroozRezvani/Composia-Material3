# Composia Material 3

A [Material Design 3](https://m3.material.io/) theme for
[Composia](https://github.com/BehroozRezvani/Composia) on Windows. The controls
use Direct2D and DirectWrite. Text uses Roboto when installed and Segoe UI otherwise.

## Installation

Add this after your Composia setup and `add_executable`. Replace `my_app`
with your target name.

```cmake
include(FetchContent)

FetchContent_Declare(ComposiaMaterial3
    GIT_REPOSITORY https://github.com/BehroozRezvani/Composia-Material3.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(ComposiaMaterial3)

target_link_libraries(my_app PRIVATE Composia::Material3)
```

The theme uses Composia 0.4. It reuses your `Composia::Controls` target or an
installed SDK and fetches a tested revision if neither is available.

<details>
<summary>Starting a new app</summary>

Use [Composia's Windows toolchain](https://github.com/BehroozRezvani/Composia#requirements).
Put these files next to your `main.cpp`.

`vcpkg.json`

```json
{ "dependencies": ["wil", "cppwinrt"] }
```

`CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_app LANGUAGES CXX)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(ComposiaMaterial3
    GIT_REPOSITORY https://github.com/BehroozRezvani/Composia-Material3.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(ComposiaMaterial3)

add_executable(my_app WIN32 main.cpp ${COMPOSIA_MANIFEST})
target_link_libraries(my_app PRIVATE Composia::Material3)
```

From an x64 Visual Studio developer PowerShell with `VCPKG_ROOT` set to your
vcpkg checkout, run

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build
```

</details>

[Install with vcpkg](ports/README.md)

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

With WIL and C++/WinRT on your CMake search path, run these commands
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
