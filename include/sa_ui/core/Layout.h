#pragma once

#include "Element.h"
#include "../platform/Font.h"
#include <algorithm>
#include <functional>
#include <vector>

namespace sa_ui {
namespace core {
namespace layout {

struct Size {
    float w{0.0f};
    float h{0.0f};
};

using ScrollLookup = std::function<float(const Element&)>;

inline const std::string& EffectiveFont(const Element& n) {
    return n.style.fontId.empty() ? token::font::body() : n.style.fontId;
}

inline int EffectiveFontSize(const Element& n) {
    return n.style.fontSize > 0 ? n.style.fontSize : token::text::base();
}

inline int EffectiveFontWeight(const Element& n) {
    return n.style.fontWeight > 0 ? n.style.fontWeight : 0;
}

inline float LineHeight(const std::string& fontId, int fontSize, int weight = 0, bool italic = false) {
    float w = 0.0f, h = 0.0f;
    platform::FontManager::MeasureSized(fontId, fontSize, "Ag", &w, &h, 0.0f, false, weight, italic);
    if (h > 0.0f) return h;
    return static_cast<float>(fontSize) * 1.2f;
}

inline float ClampWidth(const Style& s, float w) {
    if (s.minWidth > 0.0f) w = (std::max)(w, s.minWidth);
    if (s.maxWidth > 0.0f) w = (std::min)(w, s.maxWidth);
    return (std::max)(0.0f, w);
}

inline float ClampHeight(const Style& s, float h) {
    if (s.minHeight > 0.0f) h = (std::max)(h, s.minHeight);
    if (s.maxHeight > 0.0f) h = (std::min)(h, s.maxHeight);
    return (std::max)(0.0f, h);
}

inline Align EffectiveAlign(const Style& parent, const Style& child) {
    if (child.alignSelf == AlignSelf::Auto) return parent.alignItems;
    switch (child.alignSelf) {
    case AlignSelf::Center: return Align::Center;
    case AlignSelf::End: return Align::End;
    case AlignSelf::Stretch: return Align::Stretch;
    default: return Align::Start;
    }
}

inline Size Measure(Element& n, float availW, float availH) {
    if (n.style.display == Display::None) {
        n.measuredWidth = 0.0f;
        n.measuredHeight = 0.0f;
        return {0.0f, 0.0f};
    }

    const Style& s = n.style;
    const float padX = s.padding.left + s.padding.right;
    const float padY = s.padding.top + s.padding.bottom;
    const bool hasAvailW = availW > 0.0f;
    const bool hasAvailH = availH > 0.0f;

    float fixedW = -1.0f;
    if (!s.isAutoWidth()) fixedW = s.isFillWidth() ? (hasAvailW ? availW : 0.0f) : s.width;
    float fixedH = -1.0f;
    if (!s.isAutoHeight()) fixedH = s.isFillHeight() ? (hasAvailH ? availH : 0.0f) : s.height;

    const float innerW = fixedW >= 0.0f ? (std::max)(0.0f, fixedW - padX) : (hasAvailW ? (std::max)(0.0f, availW - padX) : 0.0f);
    const float innerH = fixedH >= 0.0f ? (std::max)(0.0f, fixedH - padY) : (hasAvailH ? (std::max)(0.0f, availH - padY) : 0.0f);
    const bool constrainedW = fixedW >= 0.0f || hasAvailW;

    float w = 0.0f;
    float h = 0.0f;

    switch (n.kind) {
    case Kind::Text: {
        const std::string& fontId = EffectiveFont(n);
        const int fontSize = EffectiveFontSize(n);
        const int fontWeight = EffectiveFontWeight(n);
        const bool fontItalic = s.italic;
        float tw = 0.0f, th = 0.0f;
        if (n.glyphCodepoint != 0) {
            platform::FontManager::MeasureGlyphW(fontId, fontSize, n.glyphCodepoint, &tw, &th);
        } else if (s.textSource == TextSource::Native) {
            platform::FontManager::MeasureNative(s.gameFont, n.text.c_str(), fontSize,
                (s.wrapText && innerW > 0.0f) ? innerW : 0.0f, s.wrapText, &tw, &th);
        } else if (s.wrapText && innerW > 0.0f) {
            platform::FontManager::MeasureSized(fontId, fontSize, n.text.c_str(), &tw, &th, innerW, true, fontWeight, fontItalic);
        } else {
            platform::FontManager::MeasureSized(fontId, fontSize, n.text.c_str(), &tw, &th, 0.0f, false, fontWeight, fontItalic);
        }
        w = fixedW >= 0.0f ? fixedW : tw + padX;
        h = fixedH >= 0.0f ? fixedH : th + padY;
        break;
    }
    case Kind::Image: {
        float tw = 0.0f, th = 0.0f;
        if (RwTexture* tex = platform::ImageManager::Get(n.imageId)) {
            if (tex->raster) {
                tw = static_cast<float>(tex->raster->width);
                th = static_cast<float>(tex->raster->height);
            }
        }
        w = fixedW >= 0.0f ? fixedW : tw + padX;
        h = fixedH >= 0.0f ? fixedH : th + padY;
        break;
    }
    case Kind::Input: {
        const std::string& fontId = EffectiveFont(n);
        const int fontSize = EffectiveFontSize(n);
        const int fontWeight = EffectiveFontWeight(n);
        float tw = 0.0f, th = 0.0f;
        const char* sample = (n.editBuffer && n.editBuffer[0])
            ? n.editBuffer
            : (n.placeholderText.empty() ? "Ag" : n.placeholderText.c_str());
        platform::FontManager::MeasureSized(fontId, fontSize, sample, &tw, &th, 0.0f, false, fontWeight, n.style.italic);
        const float lh = th > 0.0f ? th : LineHeight(fontId, fontSize, fontWeight, n.style.italic);
        if (n.multiline) {
            w = fixedW >= 0.0f ? fixedW : (constrainedW ? innerW + padX : (std::max)(tw, 160.0f) + padX);
            h = fixedH >= 0.0f ? fixedH : (lh * 3.0f + padY);
        } else {
            w = fixedW >= 0.0f ? fixedW : (std::max)(tw, 120.0f) + padX;
            h = fixedH >= 0.0f ? fixedH : lh + padY;
        }
        break;
    }
    case Kind::Box: {
        const bool rowWrap = s.direction == FlexDirection::Row && s.wrap == FlexWrap::Wrap;
        if (rowWrap && constrainedW && innerW > 0.0f) {
            // Wrap-aware row measurement: pack children into lines of width innerW.
            float lineW = 0.0f;
            float lineH = 0.0f;
            float widest = 0.0f;
            float totalH = 0.0f;
            int lineItems = 0;
            for (auto& c : n.children) {
                if (c.style.display == Display::None) continue;
                if (c.isOverlay) continue;
                if (c.style.position == Position::Absolute) continue;
                const Style& cs = c.style;
                const float cmx = cs.margin.left + cs.margin.right;
                const float cmy = cs.margin.top + cs.margin.bottom;
                Size ms = Measure(c, innerW, fixedH >= 0.0f ? innerH : 0.0f);
                float main = 0.0f;
                if (cs.isFillWidth()) main = (std::max)(0.0f, innerW - cmx);
                else if (cs.flexBasis > 0.0f) main = cs.flexBasis;
                else if (cs.flexBasisZero) main = 0.0f;
                else main = ms.w;
                const float outerW = (std::min)(main + cmx, innerW);
                const float outerH = ms.h + cmy;
                if (lineItems > 0 && lineW + s.gap + outerW > innerW + 0.01f) {
                    widest = (std::max)(widest, lineW);
                    totalH += lineH + s.gap;
                    lineW = 0.0f;
                    lineH = 0.0f;
                    lineItems = 0;
                }
                if (lineItems > 0) lineW += s.gap;
                lineW += outerW;
                lineH = (std::max)(lineH, outerH);
                ++lineItems;
            }
            if (lineItems > 0) {
                widest = (std::max)(widest, lineW);
                totalH += lineH;
            }
            w = fixedW >= 0.0f ? fixedW : (std::min)(widest, innerW) + padX;
            h = fixedH >= 0.0f ? fixedH : totalH + padY;
            break;
        }

        float totalMain = 0.0f;
        float crossMax = 0.0f;
        int flowCount = 0;
        for (auto& c : n.children) {
            if (c.style.display == Display::None) continue;
            if (c.isOverlay) continue;
            if (c.style.position == Position::Absolute) continue;
            const Style& cs = c.style;
            const float cmx = cs.margin.left + cs.margin.right;
            const float cmy = cs.margin.top + cs.margin.bottom;
            if (s.direction == FlexDirection::Column) {
                Size ms = Measure(c, constrainedW ? innerW : 0.0f, fixedH >= 0.0f ? innerH : 0.0f);
                totalMain += ms.h + cmy;
                crossMax = (std::max)(crossMax, ms.w + cmx);
            } else {
                const bool growable = cs.flexGrow > 0.0f || cs.flexShrink > 0.0f || cs.isFillWidth();
                Size ms = Measure(c, (constrainedW && growable) ? innerW : 0.0f, fixedH >= 0.0f ? innerH : 0.0f);
                const float basis = cs.flexBasis > 0.0f ? cs.flexBasis : (cs.flexBasisZero ? 0.0f : ms.w);
                totalMain += basis + cmx;
                crossMax = (std::max)(crossMax, ms.h + cmy);
            }
            ++flowCount;
        }
        const float gapTotal = s.gap * static_cast<float>(flowCount > 1 ? flowCount - 1 : 0);
        if (s.direction == FlexDirection::Column) {
            w = fixedW >= 0.0f ? fixedW : crossMax + padX;
            h = fixedH >= 0.0f ? fixedH : totalMain + gapTotal + padY;
        } else {
            w = fixedW >= 0.0f ? fixedW : totalMain + gapTotal + padX;
            h = fixedH >= 0.0f ? fixedH : crossMax + padY;
        }
        break;
    }
    }

    w = ClampWidth(s, w);
    h = ClampHeight(s, h);
    n.measuredWidth = w;
    n.measuredHeight = h;
    return {w, h};
}

inline void Arrange(Element& n, const Rect& rect, const ScrollLookup& scrollOf);

inline void Arrange(Element& n, const Rect& rect, const ScrollLookup& scrollOf) {
    if (n.style.display == Display::None) return;
    n.rect = rect;
    if (n.kind != Kind::Box) return;

    const Style& s = n.style;
    Rect content = rect.inset(s.padding.left, s.padding.top, s.padding.right, s.padding.bottom);
    if (content.right < content.left) content.right = content.left;
    if (content.bottom < content.top) content.bottom = content.top;

    const bool column = s.direction == FlexDirection::Column;
    const float contentMain = column ? content.height() : content.width();
    const float contentCross = column ? content.width() : content.height();

    std::vector<size_t> flow;
    flow.reserve(n.children.size());
    for (size_t i = 0; i < n.children.size(); ++i) {
        Element& c = n.children[i];
        if (c.style.display == Display::None) continue;
        if (c.isOverlay) continue;
        if (c.style.position == Position::Absolute) continue;
        flow.push_back(i);
    }

    // ------------------------------------------------------------------
    // Row + Wrap: partition into lines, then flex/justify/align per line.
    // ------------------------------------------------------------------
    if (!column && s.wrap == FlexWrap::Wrap && contentMain > 0.0f) {
        struct WItem {
            size_t idx;
            float main;
            float cross;
            float mL, mT, mR, mB;
            bool crossAuto;
            Align align;
        };
        struct WLine {
            std::vector<WItem> items;
            float width{0.0f};
            float cross{0.0f};
        };

        std::vector<WLine> lines;
        for (size_t idx : flow) {
            Element& c = n.children[idx];
            const Style& cs = c.style;
            const float marginLR = cs.margin.left + cs.margin.right;
            const float measuredMain = c.measuredWidth;
            const float measuredCross = c.measuredHeight;
            float mainSize = 0.0f;
            if (cs.isFillWidth()) mainSize = (std::max)(0.0f, contentMain - marginLR);
            else if (cs.flexBasis > 0.0f) mainSize = cs.flexBasis;
            else if (cs.flexBasisZero) mainSize = 0.0f;
            else mainSize = measuredMain;
            mainSize = ClampWidth(cs, mainSize);
            const float outerW = (std::min)(mainSize + marginLR, contentMain);

            WItem item;
            item.idx = idx;
            item.main = mainSize;
            item.cross = measuredCross;
            item.mL = cs.margin.left;
            item.mT = cs.margin.top;
            item.mR = cs.margin.right;
            item.mB = cs.margin.bottom;
            item.crossAuto = cs.isAutoHeight();
            item.align = EffectiveAlign(s, cs);

            if (!lines.empty() && lines.back().width + s.gap + outerW > contentMain + 0.01f) {
                lines.push_back(WLine{});
            }
            if (lines.empty()) lines.push_back(WLine{});
            WLine& line = lines.back();
            if (!line.items.empty()) line.width += s.gap;
            line.width += outerW;
            line.items.push_back(item);
        }

        float totalH = 0.0f;
        for (auto& line : lines) {
            float lineCross = 0.0f;
            for (auto& it : line.items) {
                lineCross = (std::max)(lineCross, it.cross + it.mT + it.mB);
            }

            // Grow/shrink along the line's main axis.
            float used = s.gap * static_cast<float>(line.items.size() > 1 ? line.items.size() - 1 : 0);
            float totalGrow = 0.0f;
            float totalShrink = 0.0f;
            for (auto& it : line.items) {
                Element& c = n.children[it.idx];
                used += it.main + it.mL + it.mR;
                totalGrow += c.style.flexGrow;
                totalShrink += c.style.flexShrink * (it.main > 0.0f ? it.main : 1.0f);
            }
            float free = contentMain - used;
            if (free > 0.0f && totalGrow > 0.0f) {
                for (auto& it : line.items) {
                    Element& c = n.children[it.idx];
                    if (c.style.flexGrow <= 0.0f) continue;
                    it.main = ClampWidth(c.style, it.main + free * (c.style.flexGrow / totalGrow));
                }
            } else if (free < 0.0f && totalShrink > 0.0f) {
                const float deficit = -free;
                for (auto& it : line.items) {
                    Element& c = n.children[it.idx];
                    if (c.style.flexShrink <= 0.0f) continue;
                    const float weight = c.style.flexShrink * (it.main > 0.0f ? it.main : 1.0f);
                    const float take = (std::min)(deficit * (weight / totalShrink), it.main);
                    it.main = ClampWidth(c.style, it.main - take);
                }
            }

            // Stretch auto cross sizes to the line cross size.
            for (auto& it : line.items) {
                if (it.crossAuto && it.align == Align::Stretch) {
                    it.cross = ClampHeight(n.children[it.idx].style, (std::max)(0.0f, lineCross - it.mT - it.mB));
                }
            }

            float usedMain = s.gap * static_cast<float>(line.items.size() > 1 ? line.items.size() - 1 : 0);
            for (auto& it : line.items) usedMain += it.main + it.mL + it.mR;
            const float leftover = contentMain - usedMain;
            float startOffset = 0.0f;
            float gapExtra = 0.0f;
            switch (s.justify) {
            case Justify::Center: startOffset = leftover * 0.5f; break;
            case Justify::End: startOffset = leftover; break;
            case Justify::Between:
                if (line.items.size() > 1) gapExtra = leftover / static_cast<float>(line.items.size() - 1);
                break;
            case Justify::Around:
                if (!line.items.empty()) {
                    startOffset = leftover / static_cast<float>(line.items.size() * 2);
                    gapExtra = leftover / static_cast<float>(line.items.size());
                }
                break;
            case Justify::Evenly:
                if (!line.items.empty()) {
                    startOffset = leftover / static_cast<float>(line.items.size() + 1);
                    gapExtra = startOffset;
                }
                break;
            default: break;
            }

            float cursorX = content.left + startOffset;
            for (auto& it : line.items) {
                Element& c = n.children[it.idx];
                float y = content.top + totalH + it.mT;
                if (it.align == Align::Center) {
                    y = content.top + totalH + ((lineCross - (it.cross + it.mT + it.mB)) * 0.5f) + it.mT;
                } else if (it.align == Align::End) {
                    y = content.top + totalH + lineCross - it.mB - it.cross;
                }
                const float x = cursorX + it.mL;
                Rect r{x, y, x + it.main, y + it.cross};
                Arrange(c, r, scrollOf);
                cursorX += it.mL + it.main + it.mR + s.gap + gapExtra;
            }
            line.cross = lineCross;
            totalH += lineCross + s.gap;
        }
        if (!lines.empty()) totalH -= s.gap;

        float offset = 0.0f;
        n.scrollContentHeight = totalH;
        n.scrollMax = 0.0f;
        if (s.scrollY) {
            n.scrollMax = (std::max)(0.0f, totalH - content.height());
            if (scrollOf) offset = (std::max)(0.0f, (std::min)(scrollOf(n), n.scrollMax));
            if (offset > 0.0f) {
                for (size_t idx : flow) {
                    Element& c = n.children[idx];
                    // Recurse shift: easiest is to re-arrange with translated rect.
                    Rect r = c.rect;
                    r.top -= offset;
                    r.bottom -= offset;
                    Arrange(c, r, scrollOf);
                }
            }
        }
    } else {
        struct Slot {
            float main{0.0f};
            float cross{0.0f};
        };
        std::vector<Slot> slots(flow.size());

        // Base sizes + flex factors
        float totalMain = 0.0f;
        float totalGrow = 0.0f;
        float totalShrink = 0.0f;
        for (size_t k = 0; k < flow.size(); ++k) {
            Element& c = n.children[flow[k]];
            const Style& cs = c.style;
            const float marginMain = column ? (cs.margin.top + cs.margin.bottom) : (cs.margin.left + cs.margin.right);
            const float marginCross = column ? (cs.margin.left + cs.margin.right) : (cs.margin.top + cs.margin.bottom);
            const float measuredMain = column ? c.measuredHeight : c.measuredWidth;
            const float measuredCross = column ? c.measuredWidth : c.measuredHeight;

            float mainSize = 0.0f;
            if (column ? cs.isFillHeight() : cs.isFillWidth()) {
                mainSize = (std::max)(0.0f, contentMain - marginMain);
            } else if (cs.flexBasis > 0.0f) {
                mainSize = cs.flexBasis;
            } else if (cs.flexBasisZero) {
                mainSize = 0.0f;
            } else {
                mainSize = measuredMain;
            }

            float crossSize = 0.0f;
            const Align effectiveAlign = EffectiveAlign(s, cs);
            const bool crossAuto = column ? cs.isAutoWidth() : cs.isAutoHeight();
            const bool crossFill = column ? cs.isFillWidth() : cs.isFillHeight();
            if (crossFill || (effectiveAlign == Align::Stretch && crossAuto)) {
                crossSize = (std::max)(0.0f, contentCross - marginCross);
            } else {
                crossSize = measuredCross;
            }

            if (column) {
                slots[k].main = ClampHeight(cs, mainSize);
                slots[k].cross = ClampWidth(cs, crossSize);
            } else {
                slots[k].main = ClampWidth(cs, mainSize);
                slots[k].cross = ClampHeight(cs, crossSize);
            }
            totalMain += slots[k].main + marginMain;
            totalGrow += cs.flexGrow;
            totalShrink += cs.flexShrink * (slots[k].main > 0.0f ? slots[k].main : 1.0f);
        }

        const float gapTotal = s.gap * static_cast<float>(flow.size() > 1 ? flow.size() - 1 : 0);
        float offset = 0.0f;
        n.scrollContentHeight = totalMain + gapTotal;
        n.scrollMax = 0.0f;
        if (s.scrollY) {
            n.scrollMax = (std::max)(0.0f, n.scrollContentHeight - contentMain);
            if (scrollOf) {
                offset = (std::max)(0.0f, (std::min)(scrollOf(n), n.scrollMax));
            }
        } else {
            float free = contentMain - gapTotal - totalMain;
            if (free > 0.0f && totalGrow > 0.0f) {
                for (size_t k = 0; k < flow.size(); ++k) {
                    Element& c = n.children[flow[k]];
                    const float share = free * (c.style.flexGrow / totalGrow);
                    slots[k].main += share;
                    if (column) slots[k].main = ClampHeight(c.style, slots[k].main);
                    else slots[k].main = ClampWidth(c.style, slots[k].main);
                }
                totalMain += free;
            } else if (free < 0.0f && totalShrink > 0.0f && !s.scrollY) {
                const float deficit = -free;
                for (size_t k = 0; k < flow.size(); ++k) {
                    Element& c = n.children[flow[k]];
                    if (c.style.flexShrink <= 0.0f) continue;
                    const float weight = c.style.flexShrink * (slots[k].main > 0.0f ? slots[k].main : 1.0f);
                    const float take = (std::min)(deficit * (weight / totalShrink), slots[k].main);
                    slots[k].main -= take;
                    if (column) slots[k].main = ClampHeight(c.style, slots[k].main);
                    else slots[k].main = ClampWidth(c.style, slots[k].main);
                }
            }
        }

        const float usedMain = [&]() {
            float sum = gapTotal;
            for (size_t k = 0; k < flow.size(); ++k) {
                Element& c = n.children[flow[k]];
                sum += slots[k].main + (column ? (c.style.margin.top + c.style.margin.bottom) : (c.style.margin.left + c.style.margin.right));
            }
            return sum;
        }();
        const float leftover = contentMain - usedMain;

        float startOffset = 0.0f;
        float gapExtra = 0.0f;
        switch (s.justify) {
        case Justify::Center: startOffset = leftover * 0.5f; break;
        case Justify::End: startOffset = leftover; break;
        case Justify::Between:
            if (flow.size() > 1) gapExtra = leftover / static_cast<float>(flow.size() - 1);
            break;
        case Justify::Around:
            if (!flow.empty()) {
                startOffset = leftover / static_cast<float>(flow.size() * 2);
                gapExtra = leftover / static_cast<float>(flow.size());
            }
            break;
        case Justify::Evenly:
            if (!flow.empty()) {
                startOffset = leftover / static_cast<float>(flow.size() + 1);
                gapExtra = startOffset;
            }
            break;
        default: break;
        }

        float cursor = (column ? content.top : content.left) + startOffset - (s.scrollY ? offset : 0.0f);
        for (size_t k = 0; k < flow.size(); ++k) {
            Element& c = n.children[flow[k]];
            const Style& cs = c.style;
            const Align effectiveAlign = EffectiveAlign(s, cs);

            const float mainSize = slots[k].main;
            const float crossSize = slots[k].cross;
            Rect r{};

            if (column) {
                const float marginTop = cs.margin.top;
                const float marginLeft = cs.margin.left;
                const float marginRight = cs.margin.right;
                float x = content.left + marginLeft;
                if (effectiveAlign == Align::Center) {
                    x = content.left + (content.width() - (crossSize + marginLeft + marginRight)) * 0.5f + marginLeft;
                } else if (effectiveAlign == Align::End) {
                    x = content.right - marginRight - crossSize;
                }
                const float y = cursor + marginTop;
                r = Rect{x, y, x + crossSize, y + mainSize};
                cursor += marginTop + mainSize + cs.margin.bottom + s.gap + gapExtra;
            } else {
                const float marginLeft = cs.margin.left;
                const float marginTop = cs.margin.top;
                const float marginBottom = cs.margin.bottom;
                float y = content.top + marginTop;
                if (effectiveAlign == Align::Center) {
                    y = content.top + (content.height() - (crossSize + marginTop + marginBottom)) * 0.5f + marginTop;
                } else if (effectiveAlign == Align::End) {
                    y = content.bottom - marginBottom - crossSize;
                }
                const float x = cursor + marginLeft;
                r = Rect{x, y, x + mainSize, y + crossSize};
                cursor += marginLeft + mainSize + cs.margin.right + s.gap + gapExtra;
            }

            Arrange(c, r, scrollOf);
        }
    }

    // Absolutely positioned children relative to this container's padding box.
    for (auto& c : n.children) {
        if (c.style.display == Display::None) continue;
        if (c.isOverlay) continue;
        if (c.style.position != Position::Absolute) continue;
        const Style& cs = c.style;
        const Size measured = Measure(c, content.width(), content.height());
        float w = cs.width > 0.0f ? cs.width : measured.w;
        float h = cs.height > 0.0f ? cs.height : measured.h;
        if (cs.hasLeft && cs.hasRight && cs.isAutoWidth()) {
            w = (std::max)(0.0f, content.width() - cs.insetLeft - cs.insetRight);
        }
        if (cs.hasTop && cs.hasBottom && cs.isAutoHeight()) {
            h = (std::max)(0.0f, content.height() - cs.insetTop - cs.insetBottom);
        }
        float x = content.left;
        if (cs.hasLeft) x = content.left + cs.insetLeft;
        else if (cs.hasRight) x = content.right - cs.insetRight - w;
        float y = content.top;
        if (cs.hasTop) y = content.top + cs.insetTop;
        else if (cs.hasBottom) y = content.bottom - cs.insetBottom - h;
        Arrange(c, Rect{x, y, x + w, y + h}, scrollOf);
    }
}

} // namespace layout
} // namespace core
} // namespace sa_ui
