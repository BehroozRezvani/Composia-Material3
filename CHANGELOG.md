# Changelog

## 0.1.4 - 2026-12-29

- Size context menus to fit the current labels, shortcuts and Windows text size.
  Default rows start at 48 DIPs. Increase `maxHeight` to show more rows without scrolling.
- Preserve rich text formatting when a text box is disabled.
- Update high-contrast switch colors as the thumb moves during a drag.
- Stop requesting animation frames while indeterminate progress is disabled.
- Refresh the background of a reused dropdown window after an appearance change.
- Detect mismatched Composia headers when loading the installed CMake package.

## 0.1.3 - 2026-12-29

- Keep the current row's focus cue above opaque content. This uses the second
  renderer in `List::set_row_renderer`. Supplying your own row renderer also
  replaces the focus cue.
- Use Composia `93e7dd8` for CMake and vcpkg. If you provide your own SDK,
  update it to that revision, then rebuild the theme and your app.

## 0.1.2 - 2026-12-27

- Keep the viewport focus ring above opaque content when the scrollbar
  is hidden or the content fits. Lists use this ring until a row is current.
- Use Composia `0f6d45e` for CMake and vcpkg. If you provide your own SDK,
  update it to a revision with `ScrollView::set_overlay_renderer`, then rebuild
  the theme and your app.

## 0.1.1 - 2026-12-27

Upgrade from 0.1.0 for fresh installs. Its pinned Composia revision is no longer available.

- Keep idle scrollbars visible when Windows is set to always show them.
- Draw focus on lists, scroll views and contrast-mode dropdowns. Set a custom
  list renderer after applying the theme.
- Size progress rings, align text fields and update slider and switch states.
- Limit animated row repaints to the affected rows.
- Use Composia 21fb0ca for source builds and vcpkg. Build the overlay from its checkout.
- Allow `Theme::apply` to style child windows.
- Honor `FETCHCONTENT_SOURCE_DIR_COMPOSIA` before searching for an installed SDK.

## 0.1.0 - 2026-12-25

- Add a vcpkg overlay for `composia-material3` and its Composia 0.4 dependency.
- Require the installed 0.4 SDK for prebuilt themes. Build both libraries from source otherwise.
- Reuse an existing Controls target or Composia 0.4 SDK and fetch Composia when needed.
- Add the standalone `Composia::Material3` CMake target, color schemes, typography and window styling.
- Style buttons, checkboxes, switches, radio groups, sliders, splitters, text fields, progress indicators,
  lists, scrollbars, dropdowns, menus and suggestions.
- Respect Windows contrast colors, text size and motion preferences.
- Add the interactive gallery, rendering tests and CMake consumer examples.
