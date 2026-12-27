# Changelog

## Unreleased

- Allow `Theme::apply` to style child windows.

## 0.1.0 - 2026-12-25

- Add a vcpkg overlay for `composia-material3` and its Composia 0.4 dependency.
- Require the installed 0.4 SDK for prebuilt themes. Build both libraries from source otherwise.
- Reuse an existing Controls target or Composia 0.4 SDK and fetch Composia when needed.
- Add the standalone `Composia::Material3` CMake target, color schemes, typography and window styling.
- Style buttons, checkboxes, switches, radio groups, sliders, splitters, text fields, progress indicators,
  lists, scrollbars, dropdowns, menus and suggestions.
- Respect Windows contrast colors, text size and motion preferences.
- Add the interactive gallery, rendering tests and CMake consumer examples.
