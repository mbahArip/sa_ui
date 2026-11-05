#pragma once

#include "LayoutContext.h"
#include "Components.h"
#include "Widgets.h"
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace sa_ui {

// Layout stacks are not component state, so they stay first-class.
inline void Flex(const FlexProps& props, const std::function<void()>& content) {
    LayoutContext::BeginFlex(props);
    if (content) content();
    LayoutContext::End();
}

inline void Grid(const GridProps& props, const std::function<void()>& content) {
    LayoutContext::BeginGrid(props);
    if (content) content();
    LayoutContext::End();
}

// -------------------------------------------------------------
// Legacy declarative helpers. Deprecated: use the ui:: builders.
// -------------------------------------------------------------
#pragma warning(push)
#pragma warning(disable: 4996)

struct CardProps {
    CRect rect{0.0f, 0.0f, 0.0f, 0.0f};
    CardPosition position{CardPosition::TopLeft};
    float marginX{40.0f};
    float marginY{40.0f};
    float width{400.0f};
    float height{300.0f};
    float padding{12.0f};
    const char* title{nullptr};
    CardBannerProps banner{};
};

[[deprecated("Use ui::Card::Make(w, h).title(...).banner(...).children(...) instead")]]
inline void Card(const CardProps& props, const std::function<void()>& content) {
    ui::Card card = (props.position == CardPosition::Manual && props.rect.right > props.rect.left)
        ? ui::Card::Make(props.rect.right - props.rect.left, props.rect.bottom - props.rect.top)
        : ui::Card::Make(props.position, props.width, props.height);
    card.margin(props.marginX, props.marginY)
        .padding(props.padding)
        .title(props.title)
        .banner(props.banner);
    card.children(content);
}

[[deprecated("Use ui::Text::Make(title).style(...) inside a ui::Card instead")]]
inline void CardHeader(const char* title, const char* description = nullptr) {
    const Theme& theme = GetTheme();
    const CRect titleRc = LayoutContext::Next(0.0f, 22.0f);
    FontManager::DrawGameFont(theme.fontStyledHeader, title, titleRc, theme.cardForeground, 0.42f, 1.10f, ALIGN_LEFT);
    if (description && description[0]) {
        const CRect descRc = LayoutContext::Next(0.0f, 16.0f);
        FontManager::DrawGameFont(theme.fontSubtitle, description, descRc, theme.mutedForeground, 0.28f, 0.82f, ALIGN_LEFT);
    }
}

[[deprecated("Use ui::Separator::Make() instead")]]
inline void Separator() {
    ui::Separator::Make().Evaluate();
}

[[deprecated("Use ui::Slider::Make(label, &value).range(min, max) instead")]]
inline bool Slider(const char* label, float* value, SliderProps props = {}) {
    ui::Slider slider = ui::Slider::Make(label, value)
        .range(props.min, props.max)
        .step(props.step)
        .showValue(props.showValue);
    if (props.type == SliderType::Percent) slider.percent();
    if (props.hasDefault) slider.defaultValue(props.defaultValue);
    return slider.Evaluate();
}

[[deprecated("Use ui::EnumSelect::Make(label, &index, items) instead")]]
inline bool IndexSelect(const char* label, int* selectedIndex, const std::vector<std::string>& items, IndexSelectProps props = {}) {
    return ui::EnumSelect::Make(label, selectedIndex, items)
        .loop(props.wrap)
        .disabled(props.disabled)
        .Evaluate();
}

[[deprecated("Use ui::EnumSelect::Make(label, &index, { ... }) instead")]]
inline bool IndexSelect(const char* label, int* selectedIndex, std::initializer_list<const char*> items, IndexSelectProps props = {}) {
    return ui::EnumSelect::Make(label, selectedIndex, items)
        .loop(props.wrap)
        .disabled(props.disabled)
        .Evaluate();
}

[[deprecated("Use ui::EnumSelect::Make(label, &index, items) instead")]]
inline bool Stepper(const char* label, int* selectedIndex, const std::vector<std::string>& items, IndexSelectProps props = {}) {
    return IndexSelect(label, selectedIndex, items, props);
}

[[deprecated("Use ui::EnumSelect::Make(label, &index, { ... }) instead")]]
inline bool Stepper(const char* label, int* selectedIndex, std::initializer_list<const char*> items, IndexSelectProps props = {}) {
    return IndexSelect(label, selectedIndex, items, props);
}

[[deprecated("Use ui::EnumSelect::Make(label, &value, { ... }) instead")]]
inline bool Stepper(const char* label, int* value, int minVal, int maxVal, int step = 1, bool wrap = false, float width = 0.0f, float height = 34.0f) {
    if (!value) return false;
    std::vector<std::string> items;
    for (int v = minVal; v <= maxVal; v += (step > 0 ? step : 1)) items.push_back(std::to_string(v));
    const int index = (*value - minVal) / (step > 0 ? step : 1);
    int selection = index;
    const bool changed = ui::EnumSelect::Make(label, &selection, items)
        .loop(wrap)
        .showIndicators(false)
        .Evaluate();
    if (changed) *value = minVal + selection * (step > 0 ? step : 1);
    return changed;
}

[[deprecated("Use ui::MenuItem::Make(label).value(text).control(fn) instead")]]
inline bool MenuItem(const char* label, MenuItemProps props = {}, const std::function<void(CRect rightRect)>& control = nullptr) {
    ui::MenuItem item = ui::MenuItem::Make(label).control(control)
        .disabled(props.disabled)
        .wrap(props.wrap)
        .divider(props.showDivider)
        .height(props.height)
        .width(props.width);
    if (props.valueText) item.value(props.valueText);
    return item.Evaluate();
}

[[deprecated("Use ui::MenuItem::Make(label).value(text) instead")]]
inline bool MenuItem(const char* label, const char* valueText, MenuItemProps props = {}) {
    props.valueText = valueText;
    return MenuItem(label, props, nullptr);
}

#pragma warning(pop)

} // namespace sa_ui
