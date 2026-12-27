#include <composia/Material3.hpp>
#include <composia/Application.hpp>
#include <composia/Controls.hpp>
#include <composia/ElementWindow.hpp>
#include <composia/Panel.hpp>
#include <composia/ScopedSurfaceDraw.hpp>
#include <composia/Text.hpp>
#include <algorithm>
#include <cmath>

using namespace composia;
namespace ui = composia::controls;
namespace md = composia::material3;

namespace {
// Reflow the same children when the window narrows, preserving focus and selection.
class Grid final : public Element {
public:
    Grid(std::size_t columns, float minimum, float gap)
        : Element({.kind = ElementLayout::Kind::grid, .gap = gap, .columns = columns}),
          maximum_(columns), columns_(columns), minimum_(minimum), gap_(gap) { observe_layout(); }
private:
    void on_layout_updated() override {
        const auto fit = static_cast<std::size_t>((bounds().width + gap_) / (minimum_ + gap_));
        const auto count = std::clamp(fit, std::size_t{1}, maximum_);
        if (count == columns_) { return; }
        columns_ = count;
        set_layout({.kind = ElementLayout::Kind::grid, .gap = gap_, .columns = columns_});
    }
    std::size_t maximum_, columns_;
    float minimum_, gap_;
};

auto row(float gap) {
    return std::make_shared<Element>(ElementLayout{.kind = ElementLayout::Kind::flex,
        .axis = layout::Axis::horizontal, .gap = gap, .crossAlign = layout::Align::center});
}

int gallery(Application& app, int show, bool smoke) {
    auto scroll = std::make_shared<ui::ScrollView>(L"Material 3 gallery");
    auto page = std::make_shared<Element>(ElementLayout{.kind = ElementLayout::Kind::stack, .gap = 16,
        .padding = layout::Insets::all(32)});
    scroll->set_content(page);

    auto header = row(16);
    auto mark = std::make_shared<Panel>(Panel::Painter{});
    mark->set_preferred_size({60, 60});
    auto heading = std::make_shared<Element>(ElementLayout{.kind = ElementLayout::Kind::stack, .gap = 2});
    heading->set_flex_grow(1);
    auto title = std::make_shared<Text>(L"Material 3");
    auto subtitle = std::make_shared<Text>(L"Composia control gallery");
    heading->add(title);
    heading->add(subtitle);
    auto mode = std::make_shared<ui::Dropdown>(L"Theme", ui::Items::strings({L"System", L"Light", L"Dark"}));
    mode->set_preferred_size({156, 64});
    mode->set_selected(0);
    mode->set_flex_shrink(false);
    header->add(mark);
    header->add(heading);
    header->add(mode);
    page->add(header);

    std::vector<std::shared_ptr<Panel>> cards;
    std::vector<std::shared_ptr<Text>> headings;
    auto card = [&](std::wstring name) {
        auto panel = std::make_shared<Panel>(Panel::Painter{}, ElementLayout{
            .kind = ElementLayout::Kind::stack, .gap = 16, .padding = layout::Insets::all(24),
            .mainAlign = layout::Align::center});
        auto label = std::make_shared<Text>(std::move(name));
        panel->add(label);
        headings.push_back(label);
        cards.push_back(panel);
        return panel;
    };

    auto actions = card(L"Buttons");
    auto buttons = std::make_shared<Grid>(5, 120, 12);
    actions->add(buttons);
    page->add(actions);
    auto columns = std::make_shared<Grid>(2, 364, 16);
    page->add(columns);

    auto left = std::make_shared<Element>(ElementLayout{.kind = ElementLayout::Kind::flex, .gap = 16});
    columns->add(left);
    auto choices = card(L"Selection controls");
    auto options = std::make_shared<Grid>(2, 140, 8);
    auto check = std::make_shared<ui::Toggle>(L"Backup", true);
    auto toggle = std::make_shared<ui::Toggle>(L"Sync", true);
    options->add(check);
    options->add(toggle);
    auto radio = std::make_shared<ui::RadioGroup>(L"Size", std::vector<std::wstring>{L"Small", L"Medium", L"Large"},
                                                  1, layout::Axis::horizontal);
    choices->add(options);
    choices->add(radio);
    for (const auto& item : radio->children()) { item->set_flex_grow(1); }
    choices->set_flex_grow(1);
    left->add(choices);

    auto progress = card(L"Slider and progress");
    auto slider = std::make_shared<ui::Slider>(L"Progress", 0, 100, 65);
    slider->set_preferred_size({120, 48});
    auto percent = std::make_shared<Text>(L"65%");
    auto track = row(16);
    slider->set_flex_grow(1);
    percent->set_flex_shrink(false);
    track->add(slider);
    track->add(percent);
    progress->add(track);
    auto bar = std::make_shared<ui::Progress>(L"Linear progress", 0, 100, slider->value());
    bar->set_preferred_size({100, 4});
    bar->set_flex_grow(1);
    auto ring = std::make_shared<ui::Progress>(L"Circular progress", 0, 100, slider->value());
    ring->set_preferred_size({40, 40});
    ring->set_flex_shrink(false);
    auto busy = std::make_shared<ui::Toggle>(L"Busy");
    auto indicators = row(20);
    indicators->add(ring);
    indicators->add(bar);
    indicators->add(busy);
    progress->add(indicators);
    progress->set_flex_grow(1);
    left->add(progress);
    auto update = [&] {
        const auto value = busy->checked() ? std::nullopt : std::optional{slider->value()};
        bar->set_value(value);
        ring->set_value(value);
        percent->set_text(std::to_wstring(std::lround(slider->value())) + L"%");
    };
    auto tracked = slider->on_change([&](double) { update(); });
    auto changed = busy->on_change([&](bool) { update(); });

    auto places = card(L"Text field and list");
    columns->add(places);
    auto field = std::make_shared<TextBox>(TextBox::Options{.name = L"City", .placeholder = L"Enter a city"}, L"London");
    places->add(field);
    auto cities = std::make_shared<ui::List>(L"Cities", ui::Items::strings({
        L"London", L"Lisbon", L"Kyoto", L"Melbourne", L"Stockholm", L"Toronto", L"Vienna", L"Berlin"}), 48, 240);
    cities->set_preferred_size({120, 240});
    cities->select(0);
    places->add(cities);
    const auto choose = [&](std::size_t index) {
        field->set_text(cities->items().label(index));
    };
    auto selected = cities->on_selection([&](ui::List::Index i) { if (i) { choose(*i); } });

    auto reset = std::make_shared<ui::Button>(L"Reset all", [&] {
        check->set_checked(true);
        toggle->set_checked(true);
        radio->select(1);
        busy->set_checked(false);
        slider->set_value(65);
        cities->select(0);
        cities->reveal(0);
        choose(0);
    });
    auto next = std::make_shared<ui::Button>(L"Next city", [&] {
        const auto i = (cities->selected().value_or(0) + 1) % cities->items().count;
        cities->select(i);
        cities->reveal(i);
    });
    auto select = std::make_shared<ui::Button>(L"Select all", [&] {
        field->request_focus();
        field->select(0, -1);
    });
    auto clear = std::make_shared<ui::Button>(L"Clear text", [&] {
        field->set_text(L"");
        field->request_focus();
    });
    auto disabled = std::make_shared<ui::Button>(L"Disabled", [] {});
    disabled->set_enabled(false);
    for (const auto& button : {reset, next, select, clear, disabled}) { buttons->add(button); }

    ElementWindow window(app, L"Composia Material 3", 840, 724, scroll);
    auto restyle = [&] {
        auto appearance = app.appearance();
        if (mode->selected() != 0) { appearance.dark = mode->selected() == 2; }
        const md::Theme theme{appearance};
        const auto colors = theme.colors();
        theme.apply(window);
        theme.apply(*title, md::TextStyle::headline);
        theme.apply(*subtitle, md::TextStyle::label);
        theme.apply(*percent, md::TextStyle::label);
        for (auto& label : headings) { theme.apply(*label, md::TextStyle::title); }
        theme.apply(*next, md::ButtonStyle::tonal);
        theme.apply(*select, md::ButtonStyle::outlined);
        theme.apply(*clear, md::ButtonStyle::text);
        theme.apply(*toggle, md::ToggleStyle::toggleSwitch);
        theme.apply(*ring, md::ProgressStyle::ring);
        for (auto& panel : cards) {
            panel->set_painter([colors, contrast = theme.high_contrast()](ScopedSurfaceDraw& draw, layout::Size s) {
                if (s.width <= 1 || s.height <= 1) { return; }
                D2D1_ROUNDED_RECT shape{{.5f, .5f, s.width - .5f, s.height - .5f}, 24, 24};
                draw.context()->FillRoundedRectangle(shape, draw.solid_brush(colors.surfaceContainer));
                if (contrast) { draw.context()->DrawRoundedRectangle(shape, draw.solid_brush(colors.outline)); }
            });
        }
        mark->set_painter([colors](ScopedSurfaceDraw& draw, layout::Size s) {
            auto* dc = draw.context().get();
            const auto center = D2D1::Point2F(s.width / 2, s.height / 2);
            const float radius = std::min(s.width, s.height) / 2;
            const auto fill = draw.solid_brush(colors.primary);
            for (int i = 0; i < 10; ++i) {
                const float a = i * .62831853f;
                dc->FillEllipse({{center.x + .68f * radius * std::cos(a), center.y + .68f * radius * std::sin(a)},
                                 .32f * radius, .32f * radius}, fill);
            }
            dc->FillEllipse({center, .8f * radius, .8f * radius}, fill);
            dc->FillEllipse({center, .37f * radius, .37f * radius}, draw.solid_brush(colors.onPrimary));
        });
    };
    auto modeChanged = mode->on_selection([&](ui::List::Index) { restyle(); });
    auto systemChanged = app.on_appearance_changed([&](const Appearance&) { restyle(); });
    restyle();
    if (smoke) {
        window.elements().set_viewport({404, 640});
        window.elements().update_layout();
        if (places->bounds().y <= left->bounds().y) { return 1; }
        window.elements().set_viewport({840, 724});
        window.elements().update_layout();
        if (places->bounds().x <= left->bounds().x) { return 1; }
        for (auto i : {1, 2}) {
            mode->set_selected(i);
            busy->set_checked(true);
            slider->set_value(i * 30);
            if (bar->value() || ring->value()) { return 1; }
            (void)window.snapshot({0, 0, 840, 724});
            busy->set_checked(false);
            if (bar->value() != slider->value() || ring->value() != slider->value()) { return 1; }
            (void)window.snapshot({0, 0, 840, 724});
        }
        return 0;
    }
    window.show(show);
    return app.run();
}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int show) try {
    Application app;
    const int result = gallery(app, show, std::wstring_view(args) == L"--smoke");
    app.close();
    return result;
} catch (...) {
    LOG_CAUGHT_EXCEPTION();
    return 1;
}
