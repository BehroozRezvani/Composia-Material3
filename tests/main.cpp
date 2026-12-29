#include <composia/Material3.hpp>
#include "../src/Motion.hpp"
#include "../src/Rows.hpp"
#include <composia/Application.hpp>
#include <composia/TextLayout.hpp>
#include <composia/ScopedSurfaceDraw.hpp>
#include <composia/TextBox.hpp>
#include <composia/Picker.hpp>
#include <composia/Progress.hpp>
#include <composia/ElementWindow.hpp>
#include <composia/Panel.hpp>
#include <composia/Text.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>

using namespace composia;
namespace ui = composia::controls;
using material3::Theme;

namespace {
void require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}

// Read a DIP position from the actual Composition atlas, including its BeginDraw offset.
std::uint32_t pixel(Application& app, ElementTree& tree, float x, float y, UINT dpi = 96, UINT width = 1, UINT height = 1) {
    using namespace winrt::Windows::Graphics::DirectX;
    const auto& graphics = app.graphics();
    auto surface = graphics.composition_device().CreateDrawingSurface({512, 512},
        DirectXPixelFormat::B8G8R8A8UIntNormalized, DirectXAlphaMode::Premultiplied);
    tree.update_layout();
    ScopedSurfaceDraw draw{surface, graphics, dpi};
    tree.paint(draw);
    auto* dc = draw.context().get();
    wil::com_ptr<ID2D1Bitmap1> copy;
    const auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        dc->GetPixelFormat());
    THROW_IF_FAILED(dc->CreateBitmap({width, height}, nullptr, 0, properties, copy.put()));
    const auto offset = draw.update_offset();
    const UINT32 left = offset.x + static_cast<UINT32>(x * dpi / 96);
    const UINT32 top = offset.y + static_cast<UINT32>(y * dpi / 96);
    const D2D1_RECT_U source{left, top, left + width, top + height};
    // CopyFromRenderTarget requires an empty clip stack. Restore the surface clip before finish.
    dc->PopAxisAlignedClip();
    const HRESULT copied = copy->CopyFromRenderTarget(nullptr, dc, &source);
    dc->PushAxisAlignedClip(draw.update_bounds(), D2D1_ANTIALIAS_MODE_ALIASED);
    THROW_IF_FAILED(copied);
    draw.finish();
    D2D1_MAPPED_RECT data;
    THROW_IF_FAILED(copy->Map(D2D1_MAP_OPTIONS_READ, &data));
    // Larger patches let tests find ink without depending on a particular glyph rasterizer.
    std::uint32_t color{};
    for (UINT row = 0; row < height; ++row) {
        for (UINT col = 0; col < width; ++col) {
            auto* b = data.bits + row * data.pitch + 4 * col;
            color = std::max(color, std::uint32_t((b[2] << 16) | (b[1] << 8) | b[0]));
        }
    }
    THROW_IF_FAILED(copy->Unmap());
    return color;
}

void motion() {
    using namespace material3::detail;
    using namespace std::chrono_literals;
    require(!Theme{Appearance{.animations = false}}.animations(), "Ignored the system motion preference");
    Transition t;
    Frame first{Time{}, true};
    require(t.to(first, 0) == 0 && !first.moving, "An initial state started an animation");
    require(t.to(first, 1) == 0 && first.moving, "The first frame skipped the starting state");
    Frame mid{first.now + 40ms, true};
    const auto value = t.to(mid, 1);
    require(value > 0 && value < 1 && t.to(mid, 0) == value, "Reversing changed the displayed value");
    Frame end{mid.now + 150ms, true};
    require(t.to(end, 0) == 0 && !end.moving, "The transition did not finish");
    t.to(end, 1);
    Frame reduced{end.now + 5ms, false};
    require(t.to(reduced, 1) == 1 && !reduced.moving, "Disabling animations left a transition running");
}

// Pump the desktop dispatcher until a renderer damages the tree. A missing tick
// fails on the deadline, independent of the machine's frame rate.
layout::Rect next_frame(ElementTree& tree) {
    const auto deadline = GetTickCount64() + 3000;
    for (;;) {
        if (auto dirty = tree.take_dirty_bounds()) { return *dirty; }
        require(GetTickCount64() < deadline, "An animation did not request another frame");
        MsgWaitForMultipleObjectsEx(0, nullptr, 30, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
}

void motion_lifetime() {
    using material3::detail::Motion;
    auto target = std::make_shared<Element>();
    ElementTree tree(target);
    tree.set_viewport({50, 50});
    (void)tree.take_dirty_bounds();
    bool stale{};
    for (int i = 0; i < 100; ++i) {
        Motion abandoned{true};
        abandoned.request([&] { stale = true; }, 1);
    }
    Motion reduced{false};
    reduced.request([&] { stale = true; }, 1);
    Motion live{true};
    int paints{};
    live.request([&] { stale = true; }, 500);
    live.request([&] { ++paints; target->invalidate(); });
    next_frame(tree);
    require(!stale && paints == 1, "A cancelled or superseded repaint ran");
}


void buttons(Application& app) {
    using namespace material3;
    auto button = std::make_shared<ui::Button>(L"Save", [] {});
    ElementTree tree(button);
    tree.set_viewport({144, 40});
    for (bool dark : {false, true}) {
        const Theme theme{Appearance{.dark = dark, .animations = false}};
        auto colors = theme.colors();
        tree.set_background(colors.surface);
        theme.apply(*button);
        require(pixel(app, tree, 1, 1) == colors.surface && pixel(app, tree, 18, 20) == colors.primary,
                "Filled button geometry");
        require(button->desired_size().height >= 40, "Button too short");
        theme.apply(*button, ButtonStyle::tonal);
        require(pixel(app, tree, 24, 18, 144) == colors.secondaryContainer, "Tonal button fill");
        theme.apply(*button, ButtonStyle::outlined);
        require(pixel(app, tree, 16, 20) == colors.surface && pixel(app, tree, 72, 0) != colors.surface,
                "Outlined button");
        theme.apply(*button, ButtonStyle::text);
        require(pixel(app, tree, 72, 0) == colors.surface, "Text button should have no border");
        theme.apply(*button, ButtonStyle::elevated);
        require(pixel(app, tree, 18, 20) == colors.surfaceContainerLow, "Elevated button surface");
    }
    ColorScheme custom;
    custom.primary = 0x006a60;
    Theme{Appearance{.textScale = 1.5f}, custom}.apply(*button);
    require(pixel(app, tree, 20, 20) == custom.primary && button->tokens().fontSize == 21,
            "Custom color or text scaling ignored");
    tree.pointer({PointerEvent::Kind::down, {40, 20}, PointerEvent::Button::left});
    (void)tree.take_dirty_bounds();
    require(pixel(app, tree, 20, 20) != custom.primary, "Press did not apply a state layer");
    next_frame(tree);
    tree.pointer({PointerEvent::Kind::up, {200, 20}, PointerEvent::Button::left});
    require(!button->state().pressed, "Cancelled press left the button down");
    Theme{Appearance{.highContrast = true, .colors = {.highlight = 0x55aa22}}, custom}.apply(*button);
    require(pixel(app, tree, 18, 20) == 0x55aa22, "Contrast palette did not override the custom scheme");
}

template<class Toggle>
void switch_drag(Application& app, ElementTree& tree, const std::shared_ptr<Toggle>& box, const Theme& theme) {
    if constexpr (requires { box->drag_position(); }) {
        using Kind = PointerEvent::Kind;
        const auto send = [&](Kind kind, float x) {
            tree.pointer({kind, {x, 20}, PointerEvent::Button::left});
        };
        int changes{};
        auto connection = box->on_change([&](bool) { ++changes; });
        send(Kind::down, 20);
        send(Kind::move, 36);
        require(box->drag_position() && !box->checked() && changes == 0 &&
                pixel(app, tree, 46, 20) == theme.colors().onSurfaceVariant,
                "Dragging a switch did not move its thumb independently of its value");
        tree.key({VK_ESCAPE, true});
        send(Kind::up, 40);
        require(!box->drag_position() && !box->checked() && changes == 0, "Escape committed a switch drag");
        send(Kind::down, 20);
        send(Kind::move, 40);
        send(Kind::up, 220);
        require(box->checked() && changes == 1, "Releasing outside the track lost the switch drag");
        theme.apply(*box);
        send(Kind::down, 40);
        send(Kind::move, 20);
        require(!box->drag_position(), "Checkbox kept the switch gesture");
        send(Kind::up, 20);
        tree.pointer_leave();
        box->set_checked(false);
    }
}

void choices(Application& app) {
    const Theme theme{Appearance{.animations = false}};
    auto box = std::make_shared<ui::Toggle>(L"Notifications", true);
    ElementTree tree(box);
    tree.set_background(theme.colors().surface);
    tree.set_viewport({200, 40});
    theme.apply(*box);
    require(pixel(app, tree, 14, 15) == theme.colors().primary, "Selected checkbox");
    theme.apply(*box, material3::ToggleStyle::toggleSwitch);
    require(pixel(app, tree, 40, 20) == theme.colors().onPrimary &&
            pixel(app, tree, 16, 20) == theme.colors().primary, "Switch on position");
    tree.pointer({PointerEvent::Kind::move, {40, 20}});
    require(pixel(app, tree, 40, 20) == theme.colors().primaryContainer, "Hovered switch handle");
    tree.pointer_leave();
    auto scheme = theme.colors();
    scheme.surface = 0xffffff;
    scheme.onSurface = 0;
    Theme{Appearance{.animations = false}, scheme}.apply(*box, material3::ToggleStyle::toggleSwitch);
    box->set_enabled(false);
    require(pixel(app, tree, 40, 20) == scheme.surface &&
            pixel(app, tree, 16, 20) == 0xe0e0e0, "Disabled switch should use a 12% track and opaque handle");
    box->set_enabled(true);
    theme.apply(*box, material3::ToggleStyle::toggleSwitch);
    tree.focus(box.get());
    tree.key({VK_SPACE, true});
    tree.key({VK_SPACE, false});
    require(!box->checked() && pixel(app, tree, 20, 20) == theme.colors().outline, "Keyboard switch");
    switch_drag(app, tree, box, theme);
    Theme{Appearance{.highContrast = true,
        .colors = {.window = 0x111111, .windowText = 0xffffff, .buttonFace = 0xffffff, .buttonText = 0}}}.apply(*box);
    tree.set_background(0x111111);
    require(pixel(app, tree, 44, 4, 96, 116, 32) > 0xaaaaaa, "Contrast toggle label on the window surface");
    Theme{Appearance{.highContrast = true, .animations = false,
        .colors = {.window = 0, .windowText = 0xffffff, .buttonFace = 0xffffff, .buttonText = 0}}}
        .apply(*box, material3::ToggleStyle::toggleSwitch);
    require(pixel(app, tree, 20, 20) == 0xffffff && pixel(app, tree, 30, 4) == 0xffffff,
            "Off switch disappeared on the window surface");
    auto group = std::make_shared<ui::RadioGroup>(L"Sort", std::vector<std::wstring>{L"Date", L"Size"});
    ElementTree radios(group);
    radios.set_viewport({180, 80});
    theme.apply(*group);
    radios.update_layout();
    radios.focus(group.get());
    radios.key({VK_DOWN, true});
    require(group->selected() == 1 && pixel(app, radios, 20, 60) == theme.colors().primary,
            "Radio indicator lost the keyboard selection");
}

void ranges(Application& app) {
    const Theme theme{Appearance{.dark = true, .animations = false}};
    for (auto axis : {layout::Axis::horizontal, layout::Axis::vertical}) {
        const bool vertical = axis == layout::Axis::vertical;
        auto slider = std::make_shared<ui::Slider>(L"Gain", -50, 50, 25, 1, 10, axis);
        theme.apply(*slider);
        ElementTree tree(slider);
        tree.set_background(theme.colors().surface);
        tree.set_viewport(vertical ? layout::Size{48, 200} : layout::Size{200, 48});
        const auto sample = [&](float at, float across) {
            return pixel(app, tree, vertical ? across : at, vertical ? 199 - at : across);
        };
        require(sample(150, 5) == theme.colors().primary && sample(153, 24) == theme.colors().surface,
                "The slider handle or its gap moved off the value");
        require((vertical ? slider->desired_size().width : slider->desired_size().height) >= 44,
                "The slider clipped its handle");
        require(sample(100, 17) == theme.colors().primary && sample(170, 17) == theme.colors().secondaryContainer,
                "The split slider tracks did not use the Material roles");
        require(sample(191, 24) == theme.colors().onSecondaryContainer, "The slider stop dot disappeared");
        tree.pointer({PointerEvent::Kind::down, vertical ? layout::Point{24, 50} : layout::Point{150, 24},
                      PointerEvent::Button::left});
        require(sample(150, 24) == theme.colors().primary && sample(151, 24) == theme.colors().surface,
                "The pressed handle did not narrow");
        tree.pointer({PointerEvent::Kind::up, vertical ? layout::Point{24, 50} : layout::Point{150, 24},
                      PointerEvent::Button::left});
        tree.pointer_leave();
        slider->set_value(-50);
        require(sample(1, 24) == theme.colors().primary, "The handle moved beyond the endpoint");
        Theme{Appearance{.highContrast = true, .animations = false,
            .colors = {.window = 0, .windowText = 0xffffff, .buttonFace = 0xffffff, .buttonText = 0}}}.apply(*slider);
        slider->set_value(-50);
        require(pixel(app, tree, vertical ? 20 : 150, vertical ? 50 : 20) == 0xffffff, "Contrast slider track");
        auto splitter = std::make_shared<ui::Splitter>(L"Divider", 0, 200, 100, axis);
        theme.apply(*splitter);
        ElementTree panes(splitter);
        panes.set_viewport(vertical ? layout::Size{200, 9} : layout::Size{9, 200});
        const auto idle = pixel(app, panes, 4, 4);
        panes.pointer({PointerEvent::Kind::move, {4, 4}});
        require(pixel(app, panes, 4, 4) != idle, "No divider feedback");
    }
}

void pump(int delay) {
    auto clock = std::make_shared<Element>();
    ElementTree signals(clock);
    signals.set_viewport({1, 1});
    (void)signals.take_dirty_bounds();
    material3::detail::Motion wake{true};
    wake.request([&] { clock->invalidate(); }, delay);
    next_frame(signals);
}

void progress(Application& app) {
    auto column = std::make_shared<Element>(ElementLayout{ElementLayout::Kind::stack});
    auto meter = std::make_shared<ui::Progress>(L"Read", 0, 100, 50);
    column->add(meter);
    ElementTree stack(column);
    stack.set_viewport({96, 100});
    const Theme sized{Appearance{}};
    sized.apply(*meter, material3::ProgressStyle::ring);
    stack.update_layout();
    require(meter->bounds().height == 40, "An unsized progress ring should reserve 40 DIPs");
    sized.apply(*meter);
    stack.update_layout();
    require(meter->bounds().height == 4, "The linear bar kept the ring's minimum height");

    auto bar = std::make_shared<ui::Progress>(L"Copy", 20, 80, 50);
    ElementTree tree(bar);
    tree.set_viewport({100, 12});
    const Theme look{Appearance{.animations = false}};
    look.apply(*bar);
    require(pixel(app, tree, 25, 6) == look.colors().primary &&
            pixel(app, tree, 70, 6) == look.colors().secondaryContainer &&
            pixel(app, tree, 98, 6) == look.colors().primary, "Progress track or stop indicator");
    tree.set_viewport({40, 40});
    look.apply(*bar, material3::ProgressStyle::ring);
    require(pixel(app, tree, 38, 20) == look.colors().primary &&
            pixel(app, tree, 2, 20) == look.colors().secondaryContainer, "Ring range or direction");
    bar->set_value(std::nullopt);
    require(pixel(app, tree, 20, 20) == look.colors().primary, "Stationary busy cue");
    for (auto style : {material3::ProgressStyle::bar, material3::ProgressStyle::ring}) {
        Theme{Appearance{}}.apply(*bar, style);
        (void)tree.take_dirty_bounds();
        pixel(app, tree, 20, 2);
        next_frame(tree);
        bar->set_enabled(false);
        pixel(app, tree, 20, 20);
        (void)tree.take_dirty_bounds();
        pump(64);
        require(!tree.take_dirty_bounds(), "Disabled busy progress kept requesting frames");
        bar->set_enabled(true);
        (void)tree.take_dirty_bounds();
        pixel(app, tree, 20, 2);
        next_frame(tree);
    }
    bar->set_value(20);
    require(pixel(app, tree, 20, 2) != look.colors().primary, "Busy motion ran into an empty ring");
}

template<class Toggle = ui::Toggle>
void switch_preview(Application& app) {
    if constexpr (!requires(Toggle& toggle) { toggle.drag_position(); }) { return; }
    const Appearance hc{.highContrast = true, .animations = false, .colors = {
        .window = 0x131326, .windowText = 0xffffff, .buttonFace = 0x202020, .buttonText = 0xededed,
        .highlight = 0x006080, .highlightText = 0xffff00}};
    auto toggle = std::make_shared<ui::Toggle>(L"Sync");
    Theme{hc}.apply(*toggle, material3::ToggleStyle::toggleSwitch);
    ElementTree tree(toggle);
    tree.set_viewport({160, 40});
    tree.pointer({PointerEvent::Kind::down, {20, 20}, PointerEvent::Button::left});
    tree.pointer({PointerEvent::Kind::move, {40, 20}, PointerEvent::Button::left});
    require(!toggle->checked() && pixel(app, tree, 20, 20) == hc.colors.highlight &&
            pixel(app, tree, 40, 20) == hc.colors.highlightText, "Switch colors lagged behind the drag");
    tree.key({VK_ESCAPE, true});
    tree.pointer({PointerEvent::Kind::up, {40, 20}, PointerEvent::Button::left});
    require(!toggle->checked() && pixel(app, tree, 40, 20) == hc.colors.window,
            "Cancelling the drag left the switch highlighted");
}

void disabled_rich_text(Application& app) {
    [&]<class Options>(Options options) {
        if constexpr (requires { options.richText; }) {
            options.richText = true;
            auto box = std::make_shared<TextBox>(options);
            box->set_rtf(R"({\rtf1\ansi{\colortbl;\red255\green0\blue0;}\cf1\fs36\b WWW})");
            Theme{Appearance{.dark = true}}.apply(*box);
            ElementTree tree(box);
            tree.set_viewport({220, 72});
            const auto ink = [&] {
                return pixel(app, tree, 6, 6, 96, 180, 60);
            };
            const auto enabled = ink();
            box->set_enabled(false);
            const auto dim = ink();
            require((dim >> 16) > (dim & 255) + 30 && (dim >> 16) < (enabled >> 16),
                    "Disabling rich text should dim the red text without recoloring it");
            Theme{Appearance{.highContrast = true, .colors = {.grayText = 0x00ff00}}}.apply(*box);
            const auto contrast = ink();
            require((contrast >> 16) > 220 && (contrast & 255) < 60, "High contrast hid the rich text");
        }
    }(TextBox::Options{});
}

void editing(Application& app) {
    TextBox::Options options{.name = L"Name", .maxLength = 16, .placeholder = L"Type a name"};
    auto box = std::make_shared<TextBox>(options, L"London");
    box->select(1, 3);
    const Theme theme{Appearance{.dark = true}};
    theme.apply(*box);
    require(box->text() == L"London" && box->selection().start == 1 && box->selection().end == 3 &&
            box->options().maxLength == 16, "Styling replaced the editor state");
    ElementTree tree(box);
    tree.set_viewport({200, 72});
    tree.focus(box.get());
    require(pixel(app, tree, 100, 8) == theme.colors().primary &&
            pixel(app, tree, 100, 63) == theme.colors().primary, "The focus outline is missing");
    require(pixel(app, tree, 0, 36) == theme.colors().primary &&
            pixel(app, tree, 199, 36, 144) == theme.colors().primary,
            "The floating caption narrowed the text box frame");
    const float lead = box->options().padding;
    require(pixel(app, tree, lead - 6, 8) == theme.colors().primary &&
            pixel(app, tree, lead - 2, 8) == theme.colors().surface,
            "The caption notch should begin four DIPs before the text");
    box->set_enabled(false);
    require(pixel(app, tree, 100, 63) == theme.tokens().disabled, "Disabled outline");
    box->set_text(L"");
    require(box->options().placeholder == options.placeholder && box->text().empty(), "Hint became a value");
}
void keyboard_focus(Application& app) {
    const Theme theme{Appearance{.highContrast = true,
        .colors = {.window = 0, .windowText = 0xffffff, .buttonFace = 0, .buttonText = 0xffffff}}};
    const auto check = [&](const auto& view) {
        view->set_renderer([](auto&&...) { throw std::runtime_error("Reapplying the theme kept the old background"); });
        ElementWindow window(app, L"Focus", 240, 100, view);
        auto& tree = window.elements();
        theme.apply(window);
        tree.set_viewport({180, 48});
        const auto idle = pixel(app, tree, 90, 0);
        tree.focus(view.get());
        SendMessageW(window.hwnd(), WM_KEYDOWN, VK_SHIFT, 0);
        require(view->focus_visible() && pixel(app, tree, 90, 0) != idle,
                "Keyboard focus was hidden by the scroll content");
        if constexpr (requires { view->set_overlay_renderer({}); }) {
            if (view->scroll_limit() == 0) { return; }
            theme.apply(*view);
            require(pixel(app, tree, 177, 14) != pixel(app, tree, 177, 36),
                    "The focus border covered the scrollbar thumb");
            view->set_scrollbar(false);
            require(pixel(app, tree, 90, 0) != idle, "Hiding the scrollbar hid the focus ring");
            view->set_scrollbar(true);
            tree.set_viewport({180, 400});
            require(pixel(app, tree, 90, 0) != idle && view->scroll_limit() == 0,
                    "The focus ring disappeared when the content fit");
            tree.focus(nullptr);
            require(pixel(app, tree, 90, 0) == idle, "The scroll view kept its focus ring after losing focus");
        }
    };
    check(std::make_shared<ui::List>(L"Empty", ui::Items::strings({}), 48, 48));
    auto list = std::make_shared<ui::List>(L"Files", ui::Items::strings({L"Readme"}), 48, 48);
    check(list);
    require(!list->selected(), "Entering the list changed the selection");

    auto view = std::make_shared<ui::ScrollView>(L"Page");
    auto page = std::make_shared<Panel>([](ScopedSurfaceDraw& draw, layout::Size size) {
        draw.context()->FillRectangle({0, 0, size.width, size.height}, draw.solid_brush(0x202020));
    });
    page->set_preferred_size({180, 220});
    view->set_content(page);
    check(view);
}

void scrollbars(Application& app) {
    for (auto axis : {layout::Axis::vertical, layout::Axis::horizontal}) {
        const bool vertical = axis == layout::Axis::vertical;
        auto view = std::make_shared<ui::ScrollView>(L"Files", axis, 100);
        auto content = std::make_shared<Element>();
        content->set_preferred_size({400, 400});
        view->set_content(content);
        Theme{Appearance{}}.apply(*view);
        ElementTree tree(view);
        tree.set_background(0xffffff);
        tree.set_viewport({100, 100});
        auto thumb = [&](float across) { return pixel(app, tree, vertical ? across : 10, vertical ? 10 : across); };
        const bool autoHide = material3::detail::auto_hide_scrollbars();
        require((thumb(97) == 0xffffff) == autoHide, "The idle scrollbar ignored the Windows preference");
        tree.pointer({PointerEvent::Kind::move, vertical ? layout::Point{96, 10} : layout::Point{10, 96}});
        (void)tree.take_dirty_bounds();
        require(thumb(94) == 0xffffff, "The scrollbar expanded in a single frame");
        const auto deadline = GetTickCount64() + 3000;
        do {
            next_frame(tree);
            require(GetTickCount64() < deadline, "Scrollbar did not expand");
        } while (thumb(94) == 0xffffff);
        if (vertical && autoHide) {
            // Hold the pointer still longer than the hide delay, without any paints.
            Theme{Appearance{}}.apply(*view);
            require(thumb(97) != 0xffffff, "The hovered scrollbar disappeared");
            pump(950);
            tree.pointer_leave();
            thumb(97);
            pump(250);
            require(thumb(97) != 0xffffff, "The fade started before the hold after leaving");
            const auto limit = GetTickCount64() + 3000;
            do {
                next_frame(tree);
                require(GetTickCount64() < limit, "The idle scrollbar did not fade");
            } while (thumb(97) != 0xffffff);
            // An eight-bit pixel can round to white before the curve reaches zero.
            // Finish the transition, then verify a settled paint asks for no more frames.
            pump(material3::detail::fast);
            require(thumb(97) == 0xffffff, "The scrollbar returned without input");
            (void)tree.take_dirty_bounds();
            pump(64);
            require(!tree.take_dirty_bounds(), "An idle scrollbar kept scheduling repaint");
        }
        tree.pointer_leave();
        Theme{Appearance{.animations = false}}.apply(*view);
        require(thumb(94) == 0xffffff && thumb(97) != 0xffffff, "Reduced motion hid the thin scrollbar");
    }
}

void popup_row_focus(Application& app, const Theme& theme, const ui::Items& items) {
    auto field = std::make_shared<ui::Dropdown>(L"City", items);
    field->set_selected(0);
    auto stack = std::make_shared<Element>(ElementLayout{ElementLayout::Kind::stack});
    stack->add(field);
    ElementWindow window(app, L"Popup", 180, 230, std::make_shared<ui::PopupHost>(stack));
    theme.apply(*field);
    auto& tree = window.elements();
    tree.set_viewport({180, 230});
    tree.update_layout();
    tree.focus(field.get());
    SendMessageW(window.hwnd(), WM_KEYDOWN, VK_SHIFT, 0);
    require(field->open(), "Dropdown did not open");
    const auto& popup = field->popup();
    auto check = [&](std::size_t current) {
        tree.update_layout();
        require(popup.current() == current, "Wrong current row");
        const auto b = popup.viewport_bounds();
        for (UINT dpi : {96u, 192u}) {
            for (std::size_t i : {0u, 1u}) {
                const auto y = b.y + popup.row_bounds(i).y + 3;
                const auto edge = pixel(app, tree, b.x + 70, y, dpi);
                require(edge == (i == current ? 0xffffffu : 0x404040u),
                        "The popup focus cue did not follow the current row over opaque content");
            }
        }
    };
    check(0);
    SendMessageW(window.hwnd(), WM_KEYDOWN, VK_DOWN, 0);
    check(1);
    SendMessageW(window.hwnd(), WM_KEYDOWN, VK_ESCAPE, 0);
    require(!field->expanded() && field->selected() == 0, "Escape committed the preview");
}

void row_focus(Application& app) {
    const Theme theme{Appearance{.highContrast = true, .colors = {.window = 0, .windowText = 0xffffff,
        .buttonFace = 0, .buttonText = 0xffffff, .highlight = 0x003399, .highlightText = 0xffffff}}};
    auto items = ui::Items::strings({L"London", L"Paris"});
    items.content = [](std::size_t) {
        return std::make_shared<Panel>([](ScopedSurfaceDraw& draw, layout::Size size) {
            draw.context()->FillRectangle({0, 0, size.width, size.height}, draw.solid_brush(0x404040));
        });
    };
    [&](const auto& list) {
        ElementWindow window(app, L"Rows", 200, 100, list);
        theme.apply(window);
        auto& tree = window.elements();
        tree.set_viewport({180, 96});
        tree.focus(list.get());
        SendMessageW(window.hwnd(), WM_KEYDOWN, VK_HOME, 0);
        require(list->focus_visible() && list->current() == 0, "The first row did not become current");
        if constexpr (requires { list->set_row_renderer({}, {}); }) {
            require(pixel(app, tree, 70, 3) == 0xffffff && pixel(app, tree, 70, 20) == 0x404040,
                    "Opaque content covered the current row's focus ring");
            SendMessageW(window.hwnd(), WM_KEYDOWN, VK_DOWN, 0);
            require(list->current() == 1 && pixel(app, tree, 70, 3) == 0x404040 &&
                    pixel(app, tree, 70, 43) == 0xffffff, "The focus ring did not follow the current row");
            popup_row_focus(app, theme, items);
            list->set_row_renderer({});
            require(pixel(app, tree, 70, 43) == 0x404040, "Replacing the row renderer kept the theme's focus ring");
            theme.apply(*list);
        }
        list->set_items(ui::Items::strings({L"London"}));
        SendMessageW(window.hwnd(), WM_KEYDOWN, VK_HOME, 0);
        require(pixel(app, tree, 70, 3) == 0xffffff, "A row without content lost its focus ring");
    }(std::make_shared<ui::List>(L"Cities", items, 40, 96));
}

void rows(Application& app) {
    const Theme theme{Appearance{.animations = false}};
    auto list = std::make_shared<ui::List>(L"Cities",
        ui::Items{10000, [](std::size_t i) { return std::to_wstring(i); }}, 48, 144);
    list->select(0);
    theme.apply(*list);
    ElementTree tree(list);
    tree.set_viewport({240, 144});
    tree.set_background(theme.colors().surface);
    require(pixel(app, tree, 120, 24) == theme.colors().secondaryContainer &&
            list->realized_count() < 10, "Selection fill or virtualization");
    // The old and new selection share a single frame request. No other rows moved.
    Theme{Appearance{}}.apply(*list);
    pixel(app, tree, 120, 24);
    list->select(1);
    (void)tree.take_dirty_bounds();
    pixel(app, tree, 120, 24);
    const auto changed = next_frame(tree);
    require(changed.contains(120, 24) && changed.contains(120, 72) && !changed.contains(120, 120),
            "Selection motion damaged the wrong rows");

    // Multiplying this index by the row height rounds up by 16 DIPs as a float.
    constexpr std::size_t distant = 7'000'001;
    auto longList = std::make_shared<ui::List>(L"Files",
        ui::Items{distant + 10, [](std::size_t i) { return std::to_wstring(i); }}, 48, 144);
    Theme{Appearance{}}.apply(*longList);
    ElementTree scrolled(longList);
    scrolled.set_viewport({240, 144});
    scrolled.update_layout();
    longList->set_scroll_offset(distant * 48.);
    pixel(app, scrolled, 120, 24);
    longList->select(distant);
    (void)scrolled.take_dirty_bounds();
    pixel(app, scrolled, 120, 24);
    const auto area = next_frame(scrolled);
    require(area.contains(120, 3) && area.contains(120, 45) && !area.contains(120, 120),
            "A scrolled selection missed part of the row");

    theme.apply(*list);
    list->set_items(ui::Items::strings({L"London", L"Prague"}));
    list->select(1);
    require(pixel(app, tree, 120, 72) == theme.colors().secondaryContainer, "Selection after replacing rows");
    Theme{Appearance{.highContrast = true,
        .colors = {.window = 0x111111, .windowText = 0xffffff, .buttonFace = 0xffffff, .buttonText = 0}}}.apply(*list);
    tree.set_background(0x111111);
    require(pixel(app, tree, 16, 6, 96, 100, 36) > 0xaaaaaa, "Contrast list label on the window surface");
    theme.apply(*list);
    app.graphics().recreate();
    require(pixel(app, tree, 120, 72) == theme.colors().secondaryContainer, "Selection after device loss");
}

template<class Picker>
constexpr bool hasPadding = requires(typename Picker::PopupPresentation p) { p.verticalPadding; };

void popups(Application& app) {
    const Theme theme{Appearance{.animations = false}};
    auto picker = std::make_shared<ui::Dropdown>(L"Theme", ui::Items::strings({L"System", L"Light", L"Dark"}));
    theme.apply(*picker);
    auto panel = std::make_shared<Element>(ElementLayout{ElementLayout::Kind::stack});
    panel->add(picker);
    ElementTree tree(std::make_shared<ui::PopupHost>(panel));
    tree.set_viewport({200, 260});
    tree.update_layout();
    const auto before = pixel(app, tree, 120, 8);
    picker->set_selected(0);
    require(before == theme.colors().outline && pixel(app, tree, 120, 8) == before, "Dropdown frame shifted on selection");
    require(picker->open(), "Dropdown did not open");
    const auto b = picker->popup().viewport_bounds();
    constexpr float padding = hasPadding<ui::Dropdown> ? 8 : 0;
    require(b.width == 200 && b.y == 64 + padding && b.height == 144 && picker->focused(),
            "The menu did not start below its field");
    require(pixel(app, tree, 116, 88) == theme.colors().secondaryContainer, "The selected row is missing");
    tree.key({VK_DOWN, true});
    tree.key({VK_ESCAPE, true});
    require(!picker->expanded() && picker->selected() == 0, "Escape committed the preview");
    picker->open();
    tree.key({VK_DOWN, true});
    tree.key({VK_RETURN, true});
    require(picker->selected() == 1, "Enter did not accept the selection");
    Theme{Appearance{.textScale = 1.5f}}.apply(*picker);
    tree.update_layout();
    require(picker->desired_size().width >= 168, "Dropdown width did not scale");
    theme.apply(*picker);
    auto trigger = std::make_shared<ui::Menu>(L"Additional commands", ui::Items::strings({L"Copy"}));
    Theme{Appearance{.highContrast = true, .colors = {.window = 0x111111, .windowText = 0xffffff,
        .buttonFace = 0xffffff, .buttonText = 0, .highlight = 0x003399, .highlightText = 0xffffff}}}.apply(*trigger);
    ElementTree button(trigger);
    button.set_viewport({250, 40});
    require(pixel(app, button, 120, 0) != 0xffffff && pixel(app, button, 196, 16) == 0xffffff &&
            trigger->desired_size().width > 150, "Menu outline, measurement or contrast face");
    button.pointer({PointerEvent::Kind::move, {100, 16}});
    require(pixel(app, button, 196, 16) == 0x003399, "High contrast menu hover");
    auto contrastField = std::make_shared<ui::Dropdown>(L"Theme", ui::Items::strings({L"Blue"}));
    ElementWindow pane(app, L"Focus", 240, 110, contrastField);
    Theme{Appearance{.highContrast = true, .colors = {.window = 0, .windowText = 0xffffff,
        .buttonFace = 0, .buttonText = 0xffffff}}}.apply(pane);
    auto& form = pane.elements();
    form.set_viewport({200, 64});
    const auto unfocused = pixel(app, form, 120, 0);
    form.focus(contrastField.get());
    SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_SHIFT, 0);
    require(pixel(app, form, 120, 0) != unfocused, "No keyboard cue on the contrast dropdown");

    ui::ContextMenu menu(L"Edit", ui::Items::strings({L"Copy"}));
    theme.apply(menu);
    auto editor = std::make_shared<TextBox>(TextBox::Options{.name = L"Filter"});
    ElementWindow window(app, L"Search", 200, 120, editor);
    ui::AutoSuggest suggestions(window, editor, [](std::wstring, ui::AutoSuggest::Reply send) { send({L"London"}); });
    theme.apply(suggestions);
    require(picker->popup().tokens().background == theme.colors().surfaceContainer &&
            suggestions.popup().tokens().background == theme.colors().surfaceContainer, "Popup surface role");
}

void window_theme(Application& app) {
    auto panel = std::make_shared<Element>(ElementLayout{ElementLayout::Kind::stack});
    auto title = std::make_shared<Text>(L"Material 3", Text::Style{.wrap = true});
    auto button = std::make_shared<ui::Button>(L"Apply", [] {});
    panel->add(title);
    panel->add(button);
    ElementWindow window(app, L"Theme", 260, 140, panel);
    Theme theme{Appearance{.dark = true, .textScale = 1.25f}};
    theme.apply(window);
    require(button->tokens() == theme.tokens() && title->style().fontSize == 20, "Tree styling");
    theme.apply(*title, material3::TextStyle::headline);
    require(title->style().fontSize == 40 && title->style().wrap &&
            title->style().foreground == theme.colors().onSurface, "Headline or application wrapping");
    Theme{Appearance{.highContrast = true, .colors = {.windowText = 0x258799}}}.apply(window);
    require(title->style().foreground == 0x258799, "High contrast text");

    auto save = std::make_shared<ui::Button>(L"Save", [] {});
    ElementWindow pane(app, L"Pane", 120, 60, save, window.hwnd());
    theme.apply(pane);
    require(save->tokens() == theme.tokens(), "Child window styling");
}
template<class Menu = ui::ContextMenu>
void menu_size([[maybe_unused]] Application& app) {
    if constexpr (requires(Menu& menu) { menu.set_measure({}); }) {
        ElementWindow owner(app, L"Menu size", 240, 160, std::make_shared<Element>());
        owner.show(SW_SHOWNORMAL);
        UpdateWindow(owner.hwnd());
        auto items = ui::Items::strings({L"Print", L"", L"Settings"});
        items.separator = [](std::size_t i) { return i == 1; };
        items.label = [label = items.label](std::size_t i) {
            require(i != 1, "Menu measured a separator label");
            return label(i);
        };
        Menu menu(L"Commands", items);
        const auto size = [&] {
            require(menu.show(owner, {10, 10}), "Context menu did not open");
            const auto row = menu.list().row_bounds(0);
            if (!items.height) {
                require(menu.list().row_bounds(1).height == ui::List::separatorHeight, "Menu resized a separator");
            }
            menu.close();
            return row;
        };
        Theme{Appearance{}}.apply(menu);
        const auto normal = size();
        const Theme large{Appearance{.textScale = 2.25f}};
        large.apply(menu);
        const auto scaled = size();
        require(scaled.height > normal.height, "Menu rows did not grow with the text");
        items.accelerator = [](std::size_t) { return std::wstring{L"Ctrl+F12"}; };
        menu.set_items(items);
        const auto shortcut = size();
        require(shortcut.width > scaled.width, "Menu did not reserve shortcut space");
        items.checked = [](std::size_t) { return true; };
        menu.set_items(items);
        const auto checked = size();
        require(checked.width > shortcut.width, "Menu did not reserve the check column");
        items.level = [](std::size_t) { return std::size_t{1}; };
        menu.set_items(items);
        require(size().width > checked.width, "Menu did not reserve tree indentation");
        items.height = [](std::size_t) { return 28.f; };
        menu.set_items(items);
        require(size().height == 28, "The theme replaced an explicit row height");
    }
}

void desktop(Application& app) {
    const Theme theme{Appearance{}};
    auto panel = std::make_shared<Element>(ElementLayout{ElementLayout::Kind::canvas});
    auto field = std::make_shared<ui::Dropdown>(L"Theme", ui::Items::strings({L"Light", L"Dark", L"System"}));
    field->set_preferred_size({160, 64});
    field->set_offset({20, 32});
    field->set_selected(1);
    panel->add(field);
    ElementWindow window(app, L"Material menus", 260, 300, panel);
    theme.apply(window);
    window.show(SW_SHOWNORMAL);
    UpdateWindow(window.hwnd());
    for (bool enabled : {true, false}) {
        Theme{Appearance{.dark = enabled, .animations = enabled}}.apply(*field);
        require(window.focus_element(*field) && field->open(), "Opening a detached popup");
        auto* popup = field->popup_window();
        require(popup && popup->is_open() && field->focused(), "Popup lost keyboard ownership");
        const auto frameRoot = popup->composition_target().root().Parent();
        require(frameRoot != nullptr, "Missing popup underlay");
        const auto surface = frameRoot.Children().First().Current().as<composition::SpriteVisual>();
        const auto fill = surface.Brush().as<composition::CompositionColorBrush>().Color();
        const auto rgb = (std::uint32_t(fill.R) << 16) | (std::uint32_t(fill.G) << 8) | fill.B;
        require(rgb == field->popup().tokens().background, "Reopening kept the previous popup color");
        const auto list = field->popup().viewport_bounds();
        require(std::abs(list.width - 160) <= 1 && std::abs(list.height - 144) <= 1, "Detached list geometry");
        if constexpr (hasPadding<ui::Dropdown>) {
            require(list.y == 8 && std::abs(popup->client_bounds().height - 160) <= 1,
                    "Detached popup did not inset its rows");
        }
        SendMessageW(window.hwnd(), WM_KEYDOWN, VK_DOWN, 0);
        SendMessageW(window.hwnd(), WM_KEYDOWN, VK_ESCAPE, 0);
        require(!field->expanded() && field->selected() == 1, "Escape accepted an uncommitted selection");
    }
    ui::ContextMenu menu(L"Commands", ui::Items::strings({L"Copy", L"Paste"}), 48);
    theme.apply(menu);
    require(menu.show(window, {20, 80}) && menu.list().tokens().background == theme.colors().surfaceContainer,
            "Menu did not inherit the popup surface");
    if constexpr (hasPadding<ui::Dropdown>) {
        require(menu.list().viewport_bounds().y == 8, "The first context command crowds the popup edge");
    }
    menu.close();
}
}

int main(int argc, char** argv) try {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    Application app{mode == "--warp"};
    if (mode == "--desktop") {
        menu_size(app);
        desktop(app);
        app.close();
        return 0;
    }
    motion();
    motion_lifetime();
    buttons(app);
    choices(app);
    ranges(app);
    progress(app);
    switch_preview(app);
    disabled_rich_text(app);
    editing(app);
    keyboard_focus(app);
    scrollbars(app);
    row_focus(app);
    rows(app);
    popups(app);
    window_theme(app);
    app.close();
    return 0;
} catch (const winrt::hresult_error& error) {
    std::wcerr << error.message().c_str() << L'\n';
    return 1;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
