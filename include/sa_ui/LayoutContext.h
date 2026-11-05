#pragma once
#include <plugin.h>
#include "CRect.h"
#include "common.h"
#include <algorithm>
#include <vector>

namespace sa_ui {

enum class FlexDirection {
    Row,
    Column
};

enum class FlexJustify {
    Start,
    Center,
    End,
    SpaceBetween,
    SpaceAround
};

enum class FlexAlign {
    Start,
    Center,
    End,
    Stretch
};

struct FlexProps {
    CRect rect{0.0f, 0.0f, 0.0f, 0.0f};
    float width{0.0f};
    float height{0.0f};
    float gap{0.0f};
    float padding{0.0f};
    FlexDirection direction{FlexDirection::Column};
    FlexJustify justify{FlexJustify::Start};
    FlexAlign align{FlexAlign::Stretch};
};

struct GridProps {
    CRect rect{0.0f, 0.0f, 0.0f, 0.0f};
    float width{0.0f};
    float height{0.0f};
    int columns{1};
    float gap{0.0f};
    float padding{0.0f};
    FlexAlign align{FlexAlign::Stretch};
};

class LayoutContext {
private:
    struct Node {
        CRect rect;
        FlexProps flex{};
        GridProps grid{};
        bool isGrid{false};
        int index{0};
    };

    static inline std::vector<Node> s_nodes;

    static CRect ResolveRect(const CRect& rect, float width, float height) {
        if (rect.right > rect.left && rect.bottom > rect.top) return rect;
        const float screenWidth = static_cast<float>(RsGlobal.maximumWidth);
        const float screenHeight = static_cast<float>(RsGlobal.maximumHeight);
        const float resolvedWidth = width > 0.0f ? width : screenWidth;
        const float resolvedHeight = height > 0.0f ? height : screenHeight;
        return CRect(0.0f, 0.0f, resolvedWidth, resolvedHeight);
    }

public:
    static bool HasContext() {
        return !s_nodes.empty();
    }

    static CRect GetAvailableRect() {
        if (s_nodes.empty()) {
            return CRect(0.0f, 0.0f, static_cast<float>(RsGlobal.maximumWidth), static_cast<float>(RsGlobal.maximumHeight));
        }
        Node& node = s_nodes.back();
        const float pad = node.isGrid ? node.grid.padding : node.flex.padding;
        return CRect(node.rect.left + pad, node.rect.top + pad, node.rect.right - pad, node.rect.bottom - pad);
    }

    static CRect BeginFlex(const FlexProps& props) {
        CRect rect = ResolveRect(props.rect, props.width, props.height);
        s_nodes.push_back({rect, props, {}, false, 0});
        return rect;
    }

    static CRect BeginGrid(const GridProps& props) {
        CRect rect = ResolveRect(props.rect, props.width, props.height);
        s_nodes.push_back({rect, {}, props, true, 0});
        return rect;
    }

    static void End() {
        if (!s_nodes.empty()) s_nodes.pop_back();
    }

    static CRect Next(float width = 0.0f, float height = 0.0f) {
        if (s_nodes.empty()) return CRect(0.0f, 0.0f, width, height);
        Node& node = s_nodes.back();
        const float left = node.rect.left + (node.isGrid ? node.grid.padding : node.flex.padding);
        const float top = node.rect.top + (node.isGrid ? node.grid.padding : node.flex.padding);
        const float right = node.rect.right - (node.isGrid ? node.grid.padding : node.flex.padding);
        const float bottom = node.rect.bottom - (node.isGrid ? node.grid.padding : node.flex.padding);
        const float availableWidth = (std::max)(0.0f, right - left);
        const float availableHeight = (std::max)(0.0f, bottom - top);

        if (node.isGrid) {
            const int columns = (std::max)(1, node.grid.columns);
            const int column = node.index % columns;
            const int row = node.index / columns;
            const float cellWidth = (availableWidth - node.grid.gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
            const float cellHeight = height > 0.0f ? height : 36.0f;
            node.index++;
            const float x = left + column * (cellWidth + node.grid.gap);
            const float y = top + row * (cellHeight + node.grid.gap);
            return CRect(x, y, x + (width > 0.0f ? width : cellWidth), y + cellHeight);
        }

        const bool row = node.flex.direction == FlexDirection::Row;
        const float gap = node.flex.gap;
        const float itemWidth = width > 0.0f ? width : availableWidth;
        const float itemHeight = height > 0.0f ? height : (row ? availableHeight : 36.0f);
        float x = left;
        float y = top;
        if (row) {
            x += node.index * (itemWidth + gap);
        } else {
            y += node.index * (itemHeight + gap);
        }
        node.index++;
        return CRect(x, y, x + itemWidth, y + itemHeight);
    }
};

} // namespace sa_ui
