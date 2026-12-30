#pragma once

#include "Common.h"
#include "Basics.h"
#include "Forms.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace sa_ui {
namespace kit {

// -------------------------------------------------------------
// Table / DataTable
// -------------------------------------------------------------
/// Static table with header and data rows.
class Table {
    std::vector<std::string> m_headers;
    std::vector<std::vector<std::string>> m_rows;
    std::string m_key;
    bool m_striped{false};
public:
    Table& header(std::vector<std::string> cols) { m_headers = std::move(cols); return *this; }
    Table& row(std::vector<std::string> cells) { m_rows.push_back(std::move(cells)); return *this; }
    Table& striped(bool v = true) { m_striped = v; return *this; }
    Table& key(const char* k) { m_key = k ? k : ""; return *this; }

    Element build() const {
        Element wrap = core::div().key(m_key.empty() ? nullptr : m_key.c_str())
            .flex_col().w_full().border(1, token::border()).rounded(token::radius::md()).clip();
        if (!m_headers.empty()) {
            Element hr = core::div().flex_row().items_center().h(38.0f).px(token::space::_3()).bg(token::muted());
            for (const auto& h : m_headers) {
                hr.child(core::text(h).flex_1().text_size(token::text::sm()).color(token::muted_foreground()));
            }
            wrap.child(hr);
        }
        for (size_t r = 0; r < m_rows.size(); ++r) {
            const auto& cells = m_rows[r];
            Element row = core::div().flex_row().items_center().h(36.0f).px(token::space::_3());
            if (m_striped && (r % 2 == 1)) row.bg(token::with_alpha(token::muted(), 90));
            row.paint([](const core::Rect& rc, const core::InteractionState&) {
                core::draw::Line(rc.left, rc.bottom, rc.right, rc.bottom, token::border(), 1.0f);
            });
            for (size_t c = 0; c < cells.size(); ++c) {
                row.child(core::text(cells[c]).flex_1().truncate().text_size(token::text::sm()).color(token::foreground()));
            }
            wrap.child(row);
        }
        return wrap;
    }
};

/// Table with search filter and sortable columns.
class DataTable {
    std::vector<std::string> m_headers;
    std::vector<std::vector<std::string>> m_rows;
    char* m_searchBuffer{nullptr};
    size_t m_searchCapacity{0};
    std::string m_key;
public:
    DataTable& columns(std::vector<std::string> cols) { m_headers = std::move(cols); return *this; }
    DataTable& row(std::vector<std::string> cells) { m_rows.push_back(std::move(cells)); return *this; }
    DataTable& search(char* buffer, size_t capacity) { m_searchBuffer = buffer; m_searchCapacity = capacity; return *this; }
    DataTable& key(const char* k) { m_key = k ? k : ""; return *this; }

    Element build() const {
        const std::string baseKey = m_key.empty() ? "datatable" : m_key;
        const std::string sortKey = baseKey + ":sort";
        const std::string dirKey = baseKey + ":dir";
        int sortCol = core::state::GetInt(sortKey, -1);
        bool ascending = core::state::GetBool(dirKey, true);

        Element col = core::div().key(baseKey).flex_col().gap(token::space::_3()).w_full();
        if (m_searchBuffer && m_searchCapacity > 0) {
            col.child(Input(m_searchBuffer, m_searchCapacity).key((baseKey + ":search").c_str()).placeholder("Filter...").build());
        }

        std::vector<std::vector<std::string>> rows = m_rows;
        if (m_searchBuffer && m_searchBuffer[0]) {
            std::string needle = m_searchBuffer;
            for (auto& ch : needle) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            rows.erase(std::remove_if(rows.begin(), rows.end(), [&](const std::vector<std::string>& cells) {
                for (const auto& c : cells) {
                    std::string lower = c;
                    for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    if (lower.find(needle) != std::string::npos) return false;
                }
                return true;
            }), rows.end());
        }
        if (sortCol >= 0 && sortCol < static_cast<int>(m_headers.size())) {
            std::sort(rows.begin(), rows.end(), [sortCol, ascending](const std::vector<std::string>& a, const std::vector<std::string>& b) {
                const std::string& av = sortCol < static_cast<int>(a.size()) ? a[sortCol] : std::string();
                const std::string& bv = sortCol < static_cast<int>(b.size()) ? b[sortCol] : std::string();
                return ascending ? av < bv : av > bv;
            });
        }

        Element table = core::div().flex_col().w_full().border(1, token::border()).rounded(token::radius::md()).clip();
        Element hr = core::div().flex_row().items_center().h(38.0f).px(token::space::_3()).bg(token::muted());
        for (size_t c = 0; c < m_headers.size(); ++c) {
            const int colIndex = static_cast<int>(c);
            Element hcell = core::div().key(baseKey + ":h:" + std::to_string(c))
                .flex_row().items_center().flex_1().h_full()
                .focus_ring(token::ring(), 1.5f).focusable(true);
            hcell.on_press([sortKey, dirKey, colIndex, sortCol, ascending]() {
                if (sortCol == colIndex) core::state::SetBool(dirKey, !ascending);
                else { core::state::SetInt(sortKey, colIndex); core::state::SetBool(dirKey, true); }
            });
            std::string label = m_headers[c];
            if (sortCol == colIndex) label += ascending ? " ^" : " v";
            hcell.child(core::text(label).text_size(token::text::sm()).color(token::muted_foreground()));
            hr.child(hcell);
        }
        table.child(hr);

        for (size_t r = 0; r < rows.size(); ++r) {
            Element row = core::div().flex_row().items_center().h(36.0f).px(token::space::_3());
            row.paint([](const core::Rect& rc, const core::InteractionState&) {
                core::draw::Line(rc.left, rc.bottom, rc.right, rc.bottom, token::border(), 1.0f);
            });
            for (size_t c = 0; c < m_headers.size(); ++c) {
                const std::string cell = c < rows[r].size() ? rows[r][c] : "";
                row.child(core::text(cell).flex_1().truncate().text_size(token::text::sm()).color(token::foreground()));
            }
            table.child(row);
        }
        if (rows.empty()) {
            table.child(core::text("No results").p(token::space::_6()).text_size(token::text::sm()).color(token::muted_foreground()));
        }
        col.child(table);
        return col;
    }
};

// -------------------------------------------------------------
// Calendar / DatePicker
// -------------------------------------------------------------
inline bool IsLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

inline int DaysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 30;
    if (month == 2 && IsLeapYear(year)) return 29;
    return days[month - 1];
}

inline int FirstWeekday(int year, int month) {
    // Sakamoto's algorithm, 0 = Sunday.
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year - (month < 3 ? 1 : 0);
    return (y + y / 4 - y / 100 + y / 400 + t[(month - 1) % 12] + 1) % 7;
}

inline const char* MonthName(int month) {
    static const char* names[] = {"January", "February", "March", "April", "May", "June",
                                  "July", "August", "September", "October", "November", "December"};
    return names[(month < 1 || month > 12) ? 0 : month - 1];
}

/// Month calendar grid bound to year/month/day ints.
class Calendar {
    int* m_year;
    int* m_month;
    int* m_day;
    std::string m_key;
public:
    Calendar(int* year, int* month, int* day) : m_year(year), m_month(month), m_day(day) {}
    Calendar& key(const char* k) { m_key = k ? k : ""; return *this; }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("calendar", m_year) : m_key;
        int year = m_year ? *m_year : 2026;
        int month = m_month ? *m_month : 1;
        if (month < 1) month = 1;
        if (month > 12) month = 12;
        int* yearPtr = m_year;
        int* monthPtr = m_month;
        int* dayPtr = m_day;

        auto shiftMonth = [yearPtr, monthPtr](int delta) {
            if (!monthPtr) return;
            int m = *monthPtr + delta;
            int y = yearPtr ? *yearPtr : 2026;
            while (m < 1) { m += 12; --y; }
            while (m > 12) { m -= 12; ++y; }
            *monthPtr = m;
            if (yearPtr) *yearPtr = y;
        };

        Element panel = core::div().key(key).flex_col().gap(token::space::_2())
            .w(280.0f).bg(token::card()).border(1, token::border())
            .rounded(token::radius::lg()).shadow(token::shadow::sm()).p(token::space::_3())
            .color(token::card_foreground());

        // Header
        Element header = core::div().flex_row().items_center().justify_between().w_full();
        Element prev = core::div().key(key + ":prev").size(28.0f, 28.0f).rounded(token::radius::md())
            .hover_bg(token::accent()).focus_ring(token::ring(), 2.0f).focusable(true)
            .on_press([shiftMonth]() { shiftMonth(-1); })
            .paint([](const core::Rect& rc, const core::InteractionState&) {
                core::draw::ChevronIcon(rc.centerX(), rc.centerY(), 12.0f, core::draw::Chevron::Left, token::foreground(), 1.6f);
            });
        header.child(prev);
        char title[64];
        snprintf(title, sizeof(title), "%s %d", MonthName(month), year);
        header.child(core::text(title).text_size(token::text::sm()).color(token::card_foreground()));
        Element next = core::div().key(key + ":next").size(28.0f, 28.0f).rounded(token::radius::md())
            .hover_bg(token::accent()).focus_ring(token::ring(), 2.0f).focusable(true)
            .on_press([shiftMonth]() { shiftMonth(1); })
            .paint([](const core::Rect& rc, const core::InteractionState&) {
                core::draw::ChevronIcon(rc.centerX(), rc.centerY(), 12.0f, core::draw::Chevron::Right, token::foreground(), 1.6f);
            });
        header.child(next);
        panel.child(header);

        // Weekday row
        Element wd = core::div().flex_row().w_full();
        static const char* dayNames[] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
        for (int i = 0; i < 7; ++i) {
            wd.child(core::text(dayNames[i]).flex_1().text_center().text_size(token::text::xs()).color(token::muted_foreground()));
        }
        panel.child(wd);

        // Grid
        const int first = FirstWeekday(year, month);
        const int count = DaysInMonth(year, month);
        Element grid = core::div().flex_col().gap(token::space::_0_5()).w_full();
        int day = 1;
        for (int week = 0; week < 6 && day <= count; ++week) {
            Element row = core::div().flex_row().gap(token::space::_0_5()).w_full();
            for (int col = 0; col < 7; ++col) {
                const int cellIndex = week * 7 + col;
                if (cellIndex < first || day > count) {
                    row.child(core::div().flex_1().h(30.0f));
                    continue;
                }
                const int d = day++;
                const bool selected = dayPtr && *dayPtr == d;
                Element cell = core::div().key(key + ":d:" + std::to_string(d))
                    .flex_row().items_center().justify_center().flex_1().h(30.0f)
                    .rounded(token::radius::md()).focusable(true)
                    .bg(selected ? token::primary() : token::with_alpha(token::background(), 0))
                    .color(selected ? token::primary_foreground() : token::foreground())
                    .hover_bg(selected ? token::primary() : token::accent()).hover_fg(selected ? token::primary_foreground() : token::accent_foreground())
                    .focus_ring(token::ring(), 2.0f)
                    .on_press([dayPtr, d]() { if (dayPtr) *dayPtr = d; });
                char buf[8];
                snprintf(buf, sizeof(buf), "%d", d);
                cell.child(core::text(buf).text_size(token::text::sm()));
                row.child(cell);
            }
            grid.child(row);
        }
        panel.child(grid);
        return panel;
    }
};

/// Date field opening a calendar popup.
class DatePicker {
    int* m_year;
    int* m_month;
    int* m_day;
    std::string m_key;
public:
    DatePicker(int* year, int* month, int* day) : m_year(year), m_month(month), m_day(day) {}
    DatePicker& key(const char* k) { m_key = k ? k : ""; return *this; }
    Element build() const {
        int year = m_year ? *m_year : 2026;
        int month = m_month ? *m_month : 1;
        int day = m_day ? *m_day : 1;
        char buf[32];
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
        Element col = core::div().key(m_key.empty() ? PtrKey("datepicker", m_day) : m_key).flex_col().gap(token::space::_2());
        col.child(core::div().flex_row().items_center().h(36.0f).px(token::space::_3())
            .bg(token::card()).border(1, token::input()).rounded(token::radius::md())
            .child(core::text(buf).text_size(token::text::base()).color(token::foreground())));
        col.child(Calendar(m_year, m_month, m_day).build());
        return col;
    }
};

// -------------------------------------------------------------
// Command palette (searchable action list)
// -------------------------------------------------------------
/// One command palette entry (label, hint, callback).
struct CommandItem {
    std::string label;
    std::string shortcut;
    std::function<void()> onSelect;
};

/// Command palette with search filter and item list.
class Command {
    char* m_searchBuffer;
    size_t m_searchCapacity;
    std::string m_key;
    std::vector<CommandItem> m_items;
public:
    Command(char* searchBuffer, size_t searchCapacity) : m_searchBuffer(searchBuffer), m_searchCapacity(searchCapacity) {}
    Command& key(const char* k) { m_key = k ? k : ""; return *this; }
    Command& item(const char* label, std::function<void()> fn) {
        m_items.push_back(CommandItem{label ? label : "", "", std::move(fn)});
        return *this;
    }
    Command& item(const char* label, const char* shortcut, std::function<void()> fn) {
        m_items.push_back(CommandItem{label ? label : "", shortcut ? shortcut : "", std::move(fn)});
        return *this;
    }

    Element build() const {
        const std::string key = m_key.empty() ? PtrKey("command", m_searchBuffer) : m_key;
        Element panel = core::div().key(key).flex_col().w(440.0f)
            .bg(token::popover()).border(1, token::border())
            .rounded(token::radius::lg()).shadow(token::shadow::lg())
            .color(token::popover_foreground()).clip();

        Element search = core::input(m_searchBuffer, m_searchCapacity)
            .key(key + ":search").placeholder("Type a command or search...")
            .h(44.0f).px(token::space::_4()).bg(token::popover()).border(0)
            .text_size(token::text::sm());
        panel.child(search);
        panel.child(Separator());

        Element list = core::div().flex_col().scroll_y().max_h(280.0f).p(token::space::_1());
        const char* filter = (m_searchBuffer && m_searchBuffer[0]) ? m_searchBuffer : nullptr;
        int shown = 0;
        for (size_t i = 0; i < m_items.size(); ++i) {
            if (filter) {
                std::string lower = m_items[i].label;
                std::string needle = filter;
                for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                for (auto& ch : needle) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                if (lower.find(needle) == std::string::npos) continue;
            }
            const CommandItem& item = m_items[i];
            Element row = core::div().key(key + ":" + std::to_string(i))
                .flex_row().items_center().justify_between().gap(token::space::_3())
                .h(34.0f).px(token::space::_2()).rounded(token::radius::sm())
                .hover_bg(token::accent()).focus_bg(token::accent())
                .focus_ring(token::ring(), 1.5f).focusable(true);
            if (item.onSelect) row.on_press(item.onSelect);
            row.child(core::text(item.label).text_size(token::text::sm()).color(token::popover_foreground()));
            if (!item.shortcut.empty()) {
                row.child(core::text(item.shortcut).text_size(token::text::xs()).color(token::muted_foreground()));
            }
            list.child(row);
            ++shown;
        }
        if (shown == 0) {
            list.child(core::text("No results found.").p(token::space::_4()).text_size(token::text::sm()).color(token::muted_foreground()));
        }
        panel.child(list);
        return panel;
    }
};

// -------------------------------------------------------------
// Chart (line / bar)
// -------------------------------------------------------------
/// Simple line chart drawn with onPaint; series() picks the chart color slot.
class LineChart {
    std::vector<float> m_values;
    float m_width{280.0f};
    float m_height{130.0f};
    int m_series{1};
public:
    LineChart(std::vector<float> values, float width = 280.0f, float height = 130.0f) : m_values(std::move(values)), m_width(width), m_height(height) {}
    LineChart& series(int index) { m_series = index; return *this; }
    Element build() const {
        const std::vector<float> vals = m_values;
        const int series = m_series;
        return core::div().size(m_width, m_height)
            .bg(token::card()).border(1, token::border()).rounded(token::radius::lg()).p(token::space::_3())
            .paint([vals, series](const core::Rect& rc, const core::InteractionState&) {
                if (vals.size() < 2) return;
                const CRGBA col = token::chart(series);
                float maxV = 0.0001f;
                for (float v : vals) maxV = (std::max)(maxV, v);
                core::draw::Line(rc.left, rc.bottom, rc.right, rc.bottom, token::border(), 1.0f);
                const float stepX = rc.width() / static_cast<float>(vals.size() - 1);
                auto pointAt = [&](size_t i) {
                    const float x = rc.left + static_cast<float>(i) * stepX;
                    const float y = rc.bottom - (vals[i] / maxV) * (rc.height() - 4.0f) - 2.0f;
                    return CVector2D{x, y};
                };
                for (size_t i = 1; i < vals.size(); ++i) {
                    const CVector2D a = pointAt(i - 1);
                    const CVector2D b = pointAt(i);
                    core::draw::Line(a.x, a.y, b.x, b.y, col, 2.0f);
                }
                for (size_t i = 0; i < vals.size(); ++i) {
                    const CVector2D p = pointAt(i);
                    core::draw::Dot(p.x, p.y, 2.5f, col);
                }
            });
    }
};

/// Simple bar chart drawn with onPaint; series() picks the chart color slot.
class BarChart {
    std::vector<float> m_values;
    float m_width{280.0f};
    float m_height{130.0f};
    int m_series{1};
public:
    BarChart(std::vector<float> values, float width = 280.0f, float height = 130.0f) : m_values(std::move(values)), m_width(width), m_height(height) {}
    BarChart& series(int index) { m_series = index; return *this; }
    Element build() const {
        const std::vector<float> vals = m_values;
        const int series = m_series;
        return core::div().size(m_width, m_height)
            .bg(token::card()).border(1, token::border()).rounded(token::radius::lg()).p(token::space::_3())
            .paint([vals, series](const core::Rect& rc, const core::InteractionState&) {
                if (vals.empty()) return;
                const CRGBA col = token::chart(series);
                float maxV = 0.0001f;
                for (float v : vals) maxV = (std::max)(maxV, v);
                core::draw::Line(rc.left, rc.bottom, rc.right, rc.bottom, token::border(), 1.0f);
                const float slot = rc.width() / static_cast<float>(vals.size());
                const float barW = (std::max)(4.0f, slot * 0.62f);
                for (size_t i = 0; i < vals.size(); ++i) {
                    const float h = (vals[i] / maxV) * (rc.height() - 4.0f);
                    const float x = rc.left + slot * static_cast<float>(i) + (slot - barW) * 0.5f;
                    core::draw::RoundedRect(core::Rect{x, rc.bottom - h, x + barW, rc.bottom}, col, token::radius::sm());
                }
            });
    }
};

// -------------------------------------------------------------
// CodeBlock / Bubble / Marker / ScrollArea
// -------------------------------------------------------------
/// Multi-line code block in the mono font.
inline Element CodeBlock(const char* code) {
    Element box = core::div().flex_col().w_full().p(token::space::_3())
        .bg(token::card()).border(1, token::border()).rounded(token::radius::md());
    box.child(core::text(code ? code : "").font(token::font::mono()).text_size(token::text::sm())
        .color(token::card_foreground()).wrap());
    return box;
}

/// Chat bubble variants.
enum class BubbleVariant { Default, Secondary, Outline };

/// Chat message bubble with optional alignment.
class Bubble {
    BubbleVariant m_variant{BubbleVariant::Default};
    bool m_alignEnd{false};
    std::vector<Element> m_children;
public:
    Bubble& variant(BubbleVariant v) { m_variant = v; return *this; }
    Bubble& align_end(bool v = true) { m_alignEnd = v; return *this; }
    Bubble& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        Element b = core::div().flex_col().gap(token::space::_1()).self_start()
            .px(token::space::_3()).py(token::space::_2()).rounded(token::radius::xl());
        switch (m_variant) {
        case BubbleVariant::Secondary: b.bg(token::secondary()).color(token::secondary_foreground()); break;
        case BubbleVariant::Outline: b.border(1, token::border()).color(token::foreground()); break;
        default: b.bg(token::primary()).color(token::primary_foreground()); break;
        }
        if (m_alignEnd) b.self_end();
        for (const auto& c : m_children) b.child(c);
        return b;
    }
};

/// Small highlighted label marker.
inline Element Marker(const char* label) {
    Element e = core::span().items_center().gap(token::space::_1()).px(token::space::_2()).py(token::space::_0_5())
        .rounded(token::radius::full()).bg(token::muted());
    e.child(core::div().size(6.0f, 6.0f).bg(token::primary()).rounded(token::radius::full()));
    e.child(core::text(label ? label : "").text_size(token::text::xs()).color(token::muted_foreground()));
    return e;
}

/// Vertical scroll container with fixed height and clipped content.
class ScrollArea {
    float m_height{200.0f};
    std::string m_key;
    std::vector<Element> m_children;
public:
    explicit ScrollArea(const char* key = "scroll") : m_key(key ? key : "") {}
    ScrollArea& height(float h) { m_height = h; return *this; }
    ScrollArea& child(Element e) { m_children.push_back(std::move(e)); return *this; }
    Element build() const {
        Element box = core::div().key(m_key.empty() ? nullptr : m_key.c_str())
            .flex_col().gap(token::space::_2()).w_full().h(m_height).scroll_y().p(token::space::_2());
        for (const auto& c : m_children) box.child(c);
        return box;
    }
};

// -------------------------------------------------------------
// Resizable (two panes + draggable divider)
// -------------------------------------------------------------
/// Two-pane split container with a draggable divider.
class Resizable {
    std::string m_key;
    float* m_leftWidth;
    float m_totalWidth{420.0f};
    float m_height{220.0f};
    float m_min{80.0f};
    std::vector<Element> m_left;
    std::vector<Element> m_right;
public:
    Resizable(const char* key, float* leftWidth) : m_key(key ? key : "resizable"), m_leftWidth(leftWidth) {}
    Resizable& total_width(float w) { m_totalWidth = w; return *this; }
    Resizable& height(float h) { m_height = h; return *this; }
    Resizable& min_width(float w) { m_min = w; return *this; }
    Resizable& left(Element e) { m_left.push_back(std::move(e)); return *this; }
    Resizable& right(Element e) { m_right.push_back(std::move(e)); return *this; }

    Element build() const {
        float* widthPtr = m_leftWidth;
        const float minW = m_min;
        const float totalW = m_totalWidth;
        const std::string key = m_key;
        Element row = core::div().key(key).flex_row().w(totalW).h(m_height)
            .border(1, token::border()).rounded(token::radius::md()).clip();

        const float leftW = widthPtr ? (std::max)(minW, (std::min)(totalW - minW - 6.0f, *widthPtr)) : totalW * 0.5f;
        Element leftPane = core::div().key(key + ":left").w(leftW).h_full().flex_col().clip().bg(token::card()).p(token::space::_3());
        for (const auto& c : m_left) leftPane.child(c);
        row.child(leftPane);

        Element handle = core::div().key(key + ":handle").w(6.0f).h_full().shrink(0.0f)
            .bg(token::border()).hover_bg(token::ring()).focus_bg(token::ring())
            .focusable(true)
            .on_drag([widthPtr, minW, totalW, key](float, float, const core::Rect&) {
                if (!widthPtr) return;
                core::Rect rc;
                if (core::Runtime::Get().RectOfKey(key.c_str(), rc)) {
                    *widthPtr = (std::max)(minW, (std::min)(rc.width() - minW - 6.0f, core::MouseX() - rc.left));
                }
            });
        row.child(handle);

        Element rightPane = core::div().key(key + ":right").flex_1().h_full().flex_col().clip().bg(token::background()).p(token::space::_3());
        for (const auto& c : m_right) rightPane.child(c);
        row.child(rightPane);
        return row;
    }
};

// -------------------------------------------------------------
// Carousel (single slide + pager controls)
// -------------------------------------------------------------
/// Horizontally paged content with prev/next controls.
class Carousel {
    std::string m_key;
    std::vector<Element> m_slides;
public:
    explicit Carousel(const char* key = "carousel") : m_key(key ? key : "") {}
    Carousel& slide(Element e) { m_slides.push_back(std::move(e)); return *this; }
    Element build() const {
        const std::string baseKey = m_key.empty() ? "carousel" : m_key;
        const std::string idxKey = baseKey + ":index";
        const int count = static_cast<int>(m_slides.size());
        int index = core::state::GetInt(idxKey, 0);
        if (count > 0) index = ((index % count) + count) % count;
        Element wrap = core::div().key(baseKey).flex_col().gap(token::space::_2()).w_full();
        Element view = core::div().key(baseKey + ":view").w_full().min_h(80.0f).clip();
        if (count > 0) view.child(m_slides[index]);
        wrap.child(view);
        if (count > 1) {
            Element controls = core::div().flex_row().items_center().justify_between().w_full();
            Element prev = Button("Prev").variant(ButtonVariant::Outline).size(ButtonSize::Sm)
                .key((baseKey + ":prev").c_str())
                .on_press([idxKey, index, count]() { core::state::SetInt(idxKey, ((index - 1) % count + count) % count); })
                .build();
            Element next = Button("Next").variant(ButtonVariant::Outline).size(ButtonSize::Sm)
                .key((baseKey + ":next").c_str())
                .on_press([idxKey, index, count]() { core::state::SetInt(idxKey, (index + 1) % count); })
                .build();
            char counter[32];
            snprintf(counter, sizeof(counter), "%d / %d", index + 1, count);
            controls.child(prev).child(core::text(counter).text_size(token::text::sm()).color(token::muted_foreground())).child(next);
            wrap.child(controls);
        }
        return wrap;
    }
};

} // namespace kit
} // namespace sa_ui
