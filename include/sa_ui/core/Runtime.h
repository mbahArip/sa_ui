#pragma once

#include "Element.h"
#include "Layout.h"
#include "Draw.h"
#include "../platform/Input.h"
#include "../token/Token.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace sa_ui {
namespace core {

struct Visual {
    CRGBA background{0, 0, 0, 0};
    CRGBA borderColor{0, 0, 0, 0};
    CRGBA textColor{0, 0, 0, 0};
    float borderWidth{0.0f};
    float radius{0.0f};
    Shadow shadow{};
    float opacity{1.0f};
};

inline Visual ResolveVisual(const Element& e, const InteractionState& st, CRGBA inheritedText) {
    Visual v;
    v.background = e.style.background;
    v.borderColor = e.style.borderColor;
    v.borderWidth = e.style.borderWidth;
    v.radius = e.style.radius;
    v.shadow = e.style.shadow;
    v.opacity = e.style.opacity;
    v.textColor = e.style.textColor.a > 0 ? e.style.textColor : inheritedText;

    auto apply = [&](const InteractionStyle& s) {
        if (s.background) v.background = *s.background;
        if (s.textColor) v.textColor = *s.textColor;
        if (s.borderColor) v.borderColor = *s.borderColor;
        if (s.borderWidth) v.borderWidth = *s.borderWidth;
        if (s.radius) v.radius = *s.radius;
        if (s.opacity) v.opacity = *s.opacity;
        if (s.shadow) v.shadow = *s.shadow;
    };
    if (st.hovered) apply(e.hoverStyle);
    if (st.pressed) apply(e.activeStyle);
    if (st.focused) apply(e.focusStyle);
    return v;
}

class Runtime {
public:
    static Runtime& Get() {
        static Runtime rt;
        return rt;
    }

    void Submit(Element&& e) {
        if (e.isOverlay) m_overlayRoots.push_back(std::move(e));
        else m_roots.push_back(std::move(e));
    }

    // Persistent string-keyed state used by kit components.
    bool GetBool(const std::string& key, bool def = false) const {
        auto it = m_bools.find(HashKey(key));
        return it == m_bools.end() ? def : it->second;
    }
    void SetBool(const std::string& key, bool value) { m_bools[HashKey(key)] = value; }
    float GetFloat(const std::string& key, float def = 0.0f) const {
        auto it = m_floats.find(HashKey(key));
        return it == m_floats.end() ? def : it->second;
    }
    void SetFloat(const std::string& key, float value) { m_floats[HashKey(key)] = value; }
    int GetInt(const std::string& key, int def = 0) const {
        auto it = m_ints.find(HashKey(key));
        return it == m_ints.end() ? def : it->second;
    }
    void SetInt(const std::string& key, int value) { m_ints[HashKey(key)] = value; }

    bool IsEditing() const { return m_editing; }
    unsigned FocusedId() const { return m_focusId; }
    unsigned LastHoveredId() const { return m_lastHoveredId; }

    // Rect from the previous frame (anchors, resizable panes, etc.).
    bool RectOfKey(const char* key, Rect& out) const {
        if (!key || !key[0]) return false;
        auto it = m_rects.find(HashKey(key));
        if (it == m_rects.end()) return false;
        out = it->second;
        return true;
    }
    void RequestFocus(const std::string& key) {
        if (key.empty()) return;
        const unsigned int target = HashKey(key);
        for (auto& f : m_focusables) {
            if (f.id == target) { m_focusId = target; return; }
        }
        m_focusId = target;
    }

    void BeginFrame(bool open) {
        m_open = open;
        m_roots.clear();
        m_overlayRoots.clear();
        m_overlays.clear();
        m_overlayRects.clear();
        m_targets.clear();
        m_focusables.clear();
        m_activeId = 0;
        m_clickedId = 0;
        platform::Input::Update(open);
        platform::Input::isEditing = m_editing;
    }

    void EndFrame(bool open) {
        m_open = open;
        m_rects.clear();
        const float screenW = static_cast<float>(RsGlobal.maximumWidth);
        const float screenH = static_cast<float>(RsGlobal.maximumHeight);
        const Rect screen{0.0f, 0.0f, screenW, screenH};

        // 1. Resolve ids for everything built this frame, in submit order so
        // positional ids stay stable when roots change zIndex.
        for (size_t i = 0; i < m_roots.size(); ++i) AssignIds(m_roots[i], 0x811c9dc5u, static_cast<int>(i));
        for (size_t i = 0; i < m_overlayRoots.size(); ++i) AssignIds(m_overlayRoots[i], 0x9e3779b9u, static_cast<int>(i));
        // Roots paint in zIndex order (equal z keeps submit order).
        std::stable_sort(m_roots.begin(), m_roots.end(), [](const Element& a, const Element& b) {
            return a.style.zIndex < b.style.zIndex;
        });

        // 2. Layout regular roots.
        for (auto& root : m_roots) {
            Style& s = root.style;
            if (s.position == Position::Absolute) {
                layout::Size sz = layout::Measure(root, screenW, screenH);
                float w = s.width > 0.0f ? s.width : (s.isFillWidth() ? screenW : sz.w);
                float h = s.height > 0.0f ? s.height : (s.isFillHeight() ? screenH : sz.h);
                if (s.hasLeft && s.hasRight && s.isAutoWidth()) w = (std::max)(0.0f, screenW - s.insetLeft - s.insetRight);
                if (s.hasTop && s.hasBottom && s.isAutoHeight()) h = (std::max)(0.0f, screenH - s.insetTop - s.insetBottom);
                float x = s.hasLeft ? s.insetLeft : (s.hasRight ? screenW - s.insetRight - w : 0.0f);
                float y = s.hasTop ? s.insetTop : (s.hasBottom ? screenH - s.insetBottom - h : 0.0f);
                layout::Arrange(root, Rect{x, y, x + w, y + h}, [this](const Element& e) { return GetScroll(e.resolvedId); });
            } else {
                layout::Size sz = layout::Measure(root, screenW, screenH);
                float w = s.width > 0.0f ? s.width : (s.isFillWidth() ? screenW : sz.w);
                float h = s.height > 0.0f ? s.height : (s.isFillHeight() ? screenH : sz.h);
                if (s.maxWidth > 0.0f) w = (std::min)(w, s.maxWidth);
                if (s.maxHeight > 0.0f) h = (std::min)(h, s.maxHeight);
                const float x = s.hasLeft ? s.insetLeft : s.margin.left;
                const float y = s.hasTop ? s.insetTop : s.margin.top;
                layout::Arrange(root, Rect{x, y, x + w, y + h}, [this](const Element& e) { return GetScroll(e.resolvedId); });
            }
        }

        // 3. Collect rects of normal elements for overlay anchoring.
        for (auto& root : m_roots) RecordRects(root);

        // 4. Collect nested overlays (those attached inside regular trees).
        for (auto& root : m_roots) CollectOverlays(root);
        // Overlay primitives submitted at root level are positioned as modal/center overlays.
        for (auto& ov : m_overlayRoots) m_overlays.push_back(OverlayEntry{&ov, nullptr, screen});

        // 5. Position + layout overlays in order (nested overlays may be appended while iterating).
        std::unordered_map<Element*, float> overlayZ;
        for (size_t i = 0; i < m_overlays.size(); ++i) {
            OverlayEntry entry = m_overlays[i];
            Element* ov = entry.el;
            if (ov->style.display == Display::None) continue;

            const Rect anchorRect = ResolveAnchor(*ov, entry);
            const bool hasAnchor = !ov->anchorKey.empty() || entry.parent != nullptr;
            layout::Size sz = layout::Measure(*ov, screenW - 16.0f, screenH - 16.0f);
            float w = ov->style.width > 0.0f ? ov->style.width : (ov->matchAnchorWidth && hasAnchor ? anchorRect.width() : (std::min)(sz.w, screenW - 8.0f));
            if (ov->style.maxWidth > 0.0f) w = (std::min)(w, ov->style.maxWidth);
            float h = ov->style.height > 0.0f ? ov->style.height : (std::min)(sz.h, screenH - 8.0f);
            if (ov->style.maxHeight > 0.0f) h = (std::min)(h, ov->style.maxHeight);

            Rect rc{};
            const bool explicitRect = ov->style.position == Position::Absolute &&
                (ov->style.hasLeft || ov->style.hasRight || ov->style.hasTop || ov->style.hasBottom);
            if (explicitRect) {
                const float rw = ov->style.width > 0.0f ? ov->style.width
                    : ((ov->style.hasLeft && ov->style.hasRight) ? (std::max)(0.0f, screenW - ov->style.insetLeft - ov->style.insetRight) : w);
                const float rh = ov->style.height > 0.0f ? ov->style.height
                    : ((ov->style.hasTop && ov->style.hasBottom) ? (std::max)(0.0f, screenH - ov->style.insetTop - ov->style.insetBottom) : h);
                const float rx = ov->style.hasLeft ? ov->style.insetLeft : (ov->style.hasRight ? screenW - ov->style.insetRight - rw : 0.0f);
                const float ry = ov->style.hasTop ? ov->style.insetTop : (ov->style.hasBottom ? screenH - ov->style.insetBottom - rh : 0.0f);
                rc = Rect{rx, ry, rx + rw, ry + rh};
            } else if (ov->modal || !hasAnchor) {
                rc = Rect{
                    (screenW - w) * 0.5f,
                    (screenH - h) * 0.5f,
                    (screenW + w) * 0.5f,
                    (screenH + h) * 0.5f
                };
            } else {
                float x = anchorRect.left;
                float y = anchorRect.bottom + ov->overlayGap;
                switch (ov->placement) {
                case Placement::Bottom: x = anchorRect.centerX() - w * 0.5f; break;
                case Placement::BottomStart: x = anchorRect.left; break;
                case Placement::BottomEnd: x = anchorRect.right - w; break;
                case Placement::Top: x = anchorRect.centerX() - w * 0.5f; y = anchorRect.top - ov->overlayGap - h; break;
                case Placement::TopStart: x = anchorRect.left; y = anchorRect.top - ov->overlayGap - h; break;
                case Placement::TopEnd: x = anchorRect.right - w; y = anchorRect.top - ov->overlayGap - h; break;
                case Placement::Right: x = anchorRect.right + ov->overlayGap; y = anchorRect.centerY() - h * 0.5f; break;
                case Placement::RightStart: x = anchorRect.right + ov->overlayGap; y = anchorRect.top; break;
                case Placement::RightEnd: x = anchorRect.right + ov->overlayGap; y = anchorRect.bottom - h; break;
                case Placement::Left: x = anchorRect.left - ov->overlayGap - w; y = anchorRect.centerY() - h * 0.5f; break;
                case Placement::LeftStart: x = anchorRect.left - ov->overlayGap - w; y = anchorRect.top; break;
                case Placement::LeftEnd: x = anchorRect.left - ov->overlayGap - w; y = anchorRect.bottom - h; break;
                default: break;
                }

                // Flip when out of bounds along the primary axis.
                const bool below = (ov->placement == Placement::Bottom || ov->placement == Placement::BottomStart || ov->placement == Placement::BottomEnd);
                const bool above = (ov->placement == Placement::Top || ov->placement == Placement::TopStart || ov->placement == Placement::TopEnd);
                const bool rightSide = (ov->placement == Placement::Right || ov->placement == Placement::RightStart || ov->placement == Placement::RightEnd);
                const bool leftSide = (ov->placement == Placement::Left || ov->placement == Placement::LeftStart || ov->placement == Placement::LeftEnd);
                if (below && y + h > screenH - 4.0f && anchorRect.top - ov->overlayGap - h >= 4.0f) {
                    y = anchorRect.top - ov->overlayGap - h;
                } else if (above && y < 4.0f && anchorRect.bottom + ov->overlayGap + h <= screenH - 4.0f) {
                    y = anchorRect.bottom + ov->overlayGap;
                } else if (rightSide && x + w > screenW - 4.0f && anchorRect.left - ov->overlayGap - w >= 4.0f) {
                    x = anchorRect.left - ov->overlayGap - w;
                } else if (leftSide && x < 4.0f && anchorRect.right + ov->overlayGap + w <= screenW - 4.0f) {
                    x = anchorRect.right + ov->overlayGap;
                }

                x = (std::max)(4.0f, (std::min)(x, screenW - 4.0f - w));
                y = (std::max)(4.0f, (std::min)(y, screenH - 4.0f - h));
                rc = Rect{x, y, x + w, y + h};
            }

            layout::Arrange(*ov, rc, [this](const Element& e) { return GetScroll(e.resolvedId); });
            RecordRects(*ov, true);
            // Nested overlays always stack above their parent; equal z keeps order.
            float effectiveZ = static_cast<float>(ov->style.zIndex);
            if (entry.parent) {
                auto parentZ = overlayZ.find(entry.parent);
                if (parentZ != overlayZ.end()) effectiveZ = (std::max)(effectiveZ, parentZ->second + 1.0f);
            }
            overlayZ[ov] = effectiveZ;
            m_overlayRects.push_back(OverlayRect{ov, rc, anchorRect, hasAnchor, ov->modal, effectiveZ});

            // Queue nested overlays inside this overlay.
            for (auto& c : ov->children) {
                if (c.isOverlay) m_overlays.push_back(OverlayEntry{&c, ov, rc});
                else CollectOverlays(c, ov, rc);
            }
        }

        // Overlays paint/hit/dismiss in effective zIndex order (equal z keeps order).
        std::stable_sort(m_overlayRects.begin(), m_overlayRects.end(), [](const OverlayRect& a, const OverlayRect& b) {
            return a.z < b.z;
        });

        // 6. Determine the active modal scope (topmost visible modal overlay blocks below).
        int modalIdx = -1;
        for (size_t i = 0; i < m_overlayRects.size(); ++i) {
            if (m_overlayRects[i].modal && m_overlayRects[i].el->style.display != Display::None) modalIdx = static_cast<int>(i);
        }

        // 7. Collect hit targets + focusables in paint order, honoring modal scope.
        for (auto& root : m_roots) {
            if (modalIdx < 0) CollectTargets(root, screen, false, nullptr);
        }
        for (size_t i = 0; i < m_overlayRects.size(); ++i) {
            if (modalIdx >= 0 && static_cast<int>(i) < modalIdx) continue;
            Element* ov = m_overlayRects[i].el;
            if (ov->style.display == Display::None) continue;
            CollectTargets(*ov, screen, true, nullptr);
        }

        for (auto& root : m_roots) ResetInteraction(root);
        for (auto& ov : m_overlayRoots) ResetInteraction(ov);

        // 8. Validate focus and set Input mirror.
        if (!m_focusables.empty()) {
            bool exists = false;
            for (auto& f : m_focusables) if (f.id == m_focusId) { exists = true; break; }
            if (!exists) m_focusId = m_focusables.front().id;
        } else {
            m_focusId = 0;
        }
        const unsigned int focusBeforeInput = m_focusId;

        const float mx = platform::Input::mousePos.x;
        const float my = platform::Input::mousePos.y;

        HitTarget* hovered = nullptr;
        for (auto it = m_targets.rbegin(); it != m_targets.rend(); ++it) {
            if (it->clip.contains(mx, my) && it->el->rect.contains(mx, my)) {
                hovered = &(*it);
                break;
            }
        }

        const unsigned hoveredId = hovered ? hovered->el->resolvedId : 0u;
        if (hoveredId != m_hoverId) {
            m_prevHoverId = m_hoverId;
            m_hoverId = hoveredId;
            if (hovered && hovered->el->onHover) hovered->el->onHover();
        } else {
            m_prevHoverId = m_hoverId;
        }

        std::vector<Element*> clickQueue;
        bool consumedCancel = false;

        // 9. Editing keys first (Enter commits before nav confirm is considered).
        if (m_editing) {
            Element* editEl = FindById(m_focusId);
            if (!editEl || editEl->kind != Kind::Input || editEl->editBuffer == nullptr || editEl->editCapacity == 0 || editEl->disabled) {
                m_editing = false;
                m_editingId = 0;
            } else {
                if (ProcessEditing(*editEl)) {
                    // Enter/Escape/Tab may end editing.
                }
                if (platform::Input::keyEnter || platform::Input::keyTab) consumedCancel = true;
                if (platform::Input::keyEscape || platform::Input::navCancel) consumedCancel = true;
            }
        }
        platform::Input::isEditing = m_editing;

        // 10. Escape / Circle: cancel edit or dismiss top overlay.
        if (!m_editing && !consumedCancel && (platform::Input::navCancel || platform::Input::keyEscape)) {
            bool dismissed = false;
            for (int i = static_cast<int>(m_overlayRects.size()) - 1; i >= 0; --i) {
                Element* ov = m_overlayRects[i].el;
                if (ov->style.display == Display::None) continue;
                if (ov->dismissOnEscape && ov->onDismiss) {
                    ov->onDismiss();
                    ov->style.display = Display::None;
                    dismissed = true;
                    break;
                }
            }
            if (dismissed) consumedCancel = true;
        }

        // 11. Mouse press / drag / release.
        if (platform::Input::mouseLeftDown) {
            bool consumedByDismiss = false;
            for (int i = static_cast<int>(m_overlayRects.size()) - 1; i >= 0; --i) {
                Element* ov = m_overlayRects[i].el;
                if (ov->style.display == Display::None) continue;

                // Passive overlays (toasts, tooltips) never block clicks.
                if (!ov->modal && (!ov->dismissOnOutside || !ov->onDismiss)) continue;

                const OverlayRect& info = m_overlayRects[i];

                // Click inside an active overlay: keep it open and stop checking below.
                if (info.rect.contains(mx, my)) break;

                // Modal backdrop click: block lower layers; dismiss if configured.
                if (ov->modal && (!ov->dismissOnOutside || !ov->onDismiss)) {
                    consumedByDismiss = true;
                    break;
                }

                const bool onAnchor = info.hasAnchor && info.anchorRect.contains(mx, my);
                if (!onAnchor) {
                    ov->onDismiss();
                    ov->style.display = Display::None;
                    consumedByDismiss = true;
                }
                break;
            }

            if (!consumedByDismiss && hovered && !hovered->el->disabled) {
                Element* el = hovered->el;
                m_activeId = el->resolvedId;
                if (el->canFocus || el->kind == Kind::Input) {
                    m_focusId = el->resolvedId;
                }
                if (el->kind == Kind::Input) {
                    m_editing = true;
                    m_editingId = el->resolvedId;
                    if (el->editBuffer) m_caret[el->resolvedId] = static_cast<int>(strlen(el->editBuffer));
                } else if (m_editing) {
                    m_editing = false;
                    m_editingId = 0;
                }
                if (el->onDrag) {
                    el->onDrag(mx - el->rect.left, my - el->rect.top, el->rect);
                }
            } else if (!consumedByDismiss) {
                if (m_editing) {
                    m_editing = false;
                    m_editingId = 0;
                }
            }
            platform::Input::isEditing = m_editing;
        }

        if (platform::Input::mouseLeft && m_activeId != 0) {
            for (auto& t : m_targets) {
                if (t.el->resolvedId == m_activeId) {
                    if (t.el->onDrag) t.el->onDrag(mx - t.el->rect.left, my - t.el->rect.top, t.el->rect);
                    break;
                }
            }
        }

        if (platform::Input::mouseLeftUp) {
            if (m_activeId != 0 && hovered && hovered->el->resolvedId == m_activeId && hovered->el->onPress && !hovered->el->disabled) {
                clickQueue.push_back(hovered->el);
                m_clickedId = m_activeId;
            }
            m_activeId = 0;
        }

        // 12. Scroll wheel over the hovered target's scroll ancestor.
        if (platform::Input::mouseWheel != 0 && hovered) {
            Element* sc = hovered->scrollAncestor;
            if (!sc) sc = hovered->el->style.scrollY ? hovered->el : nullptr;
            if (sc) {
                float offset = GetScroll(sc->resolvedId) - static_cast<float>(platform::Input::mouseWheel) * 40.0f;
                offset = (std::max)(0.0f, (std::min)(offset, sc->scrollMax));
                m_scroll[sc->resolvedId] = offset;
            }
        }

        // 13. Keyboard / gamepad navigation.
        if (!m_editing && !consumedCancel && m_focusables.size() > 0) {
            Element* focused = FindById(m_focusId);
            int idx = -1;
            for (size_t i = 0; i < m_focusables.size(); ++i) {
                if (m_focusables[i].id == m_focusId) { idx = static_cast<int>(i); break; }
            }
            if (idx < 0) idx = 0;

            // If the focused element anchors an open overlay (Select/Menu), arrows move inside it.
            Element* anchoredOverlay = nullptr;
            if (focused && !focused->keyName.empty()) {
                for (auto& info : m_overlayRects) {
                    if (info.el->style.display != Display::None && info.el->anchorKey == focused->keyName) {
                        anchoredOverlay = info.el;
                        break;
                    }
                }
            }
            std::vector<unsigned int> scopeIds;
            if (anchoredOverlay) CollectFocusIds(*anchoredOverlay, scopeIds);

            auto moveScope = [&](int delta) {
                if (scopeIds.empty()) return;
                int current = -1;
                for (size_t i = 0; i < scopeIds.size(); ++i) {
                    if (scopeIds[i] == m_focusId) { current = static_cast<int>(i); break; }
                }
                const int n = static_cast<int>(scopeIds.size());
                int next = 0;
                if (current < 0) next = delta > 0 ? 0 : n - 1;
                else next = ((current + delta) % n + n) % n;
                m_focusId = scopeIds[next];
            };

            auto moveFocus = [&](int delta) {
                if (!scopeIds.empty()) {
                    moveScope(delta);
                    return;
                }
                const int n = static_cast<int>(m_focusables.size());
                idx = ((idx + delta) % n + n) % n;
                m_focusId = m_focusables[idx].id;
            };

            const bool hasAdjust = focused && focused->onAdjust != nullptr;
            const float adjustDir = (platform::Input::navRight ? 1.0f : 0.0f) - (platform::Input::navLeft ? 1.0f : 0.0f);
            if (hasAdjust) {
                if (adjustDir != 0.0f && !focused->disabled) {
                    focused->onAdjust(adjustDir);
                }
                if (platform::Input::navDown) moveFocus(1);
                if (platform::Input::navUp) moveFocus(-1);
            } else {
                if (platform::Input::navDown || platform::Input::navRight) moveFocus(1);
                else if (platform::Input::navUp || platform::Input::navLeft) moveFocus(-1);

                if (platform::Input::navTabNext) moveFocus(1);
                if (platform::Input::navTabPrev) moveFocus(-1);
            }

            if (platform::Input::navConfirm && focused && !focused->disabled) {
                if (focused->kind == Kind::Input) {
                    m_editing = true;
                    m_editingId = focused->resolvedId;
                    if (focused->editBuffer) m_caret[focused->resolvedId] = static_cast<int>(strlen(focused->editBuffer));
                    platform::Input::isEditing = true;
                } else if (focused->onPress) {
                    clickQueue.push_back(focused);
                    m_clickedId = focused->resolvedId;
                }
            }
        }

        // 13b. Keep newly-focused elements visible inside their scroll container.
        if (m_focusId != focusBeforeInput) {
            for (auto& f : m_focusables) {
                if (f.id != m_focusId || !f.scrollAncestor) continue;
                Element* sc = f.scrollAncestor;
                Element* el = f.el;
                float offset = GetScroll(sc->resolvedId);
                const float viewTop = sc->rect.top + sc->style.padding.top + offset;
                const float viewBottom = sc->rect.bottom - sc->style.padding.bottom + offset;
                const float pad = 6.0f;
                if (el->rect.top < viewTop) offset -= (viewTop - el->rect.top) + pad;
                else if (el->rect.bottom > viewBottom) offset += (el->rect.bottom - viewBottom) + pad;
                offset = (std::max)(0.0f, (std::min)(offset, sc->scrollMax));
                if (offset != GetScroll(sc->resolvedId)) {
                    m_scroll[sc->resolvedId] = offset;
                    layout::Arrange(*sc, sc->rect, [this](const Element& e) { return GetScroll(e.resolvedId); });
                }
                break;
            }
        }

        // 14. Update interaction flags before paint.
        m_lastHoveredId = m_hoverId;
        for (auto& t : m_targets) {
            Element* el = t.el;
            el->interaction.hovered = (el->resolvedId == m_hoverId);
            el->interaction.pressed = (el->resolvedId == m_activeId && platform::Input::mouseLeft);
            el->interaction.focused = (el->resolvedId == m_focusId);
            el->interaction.clicked = (el->resolvedId == m_clickedId);
        }
        if (Element* f = FindById(m_focusId)) f->interaction.focused = true;

        // Focus callbacks when the focused element changes.
        if (m_focusId != m_reportedFocusId) {
            Element* oldFocus = FindById(m_reportedFocusId);
            Element* newFocus = FindById(m_focusId);
            if (oldFocus && oldFocus != newFocus && oldFocus->onBlur) oldFocus->onBlur();
            if (newFocus && newFocus != oldFocus && newFocus->onFocus) newFocus->onFocus();
            m_reportedFocusId = m_focusId;
        }

        // 15. Invoke queued press callbacks.
        platform::Input::navFocusId = m_focusId;
        for (Element* el : clickQueue) {
            if (el->onPress) el->onPress();
        }

        // 16. Paint: root tree, then overlays (modal backdrops directly under their overlay).
        const CRGBA rootText = token::foreground();
        for (auto& root : m_roots) PaintNode(root, screen, rootText);
        for (size_t i = 0; i < m_overlayRects.size(); ++i) {
            Element* ov = m_overlayRects[i].el;
            if (ov->style.display == Display::None) continue;
            if (ov->modal) {
                if (ov->style.backdropBlur > 0.0f) draw::BackdropBlur(screen, 0.0f, ov->style.backdropBlur, 1.0f);
                if (ov->backdropColor.a > 0) draw::Rect(screen, ov->backdropColor);
                draw::PushClip(screen);
                PaintNode(*ov, screen, rootText);
                draw::PopClip();
            } else {
                if (ov->style.backdropBlur > 0.0f) draw::BackdropBlur(m_overlayRects[i].rect, ov->style.radius, ov->style.backdropBlur, 1.0f);
                PaintNode(*ov, screen, rootText);
            }
        }

        platform::Input::PostFrame(open);
    }

private:
    struct OverlayEntry {
        Element* el;
        Element* parent;
        Rect parentRect;
    };
    struct OverlayRect {
        Element* el;
        Rect rect;
        Rect anchorRect;
        bool hasAnchor;
        bool modal;
        float z;
    };
    struct HitTarget {
        Element* el;
        Rect clip;
        bool topLayer;
        Element* scrollAncestor;
    };
    struct FocusEntry {
        unsigned int id;
        Element* el;
        Element* scrollAncestor;
    };

    bool m_open{false};
    std::vector<Element> m_roots;
    std::vector<Element> m_overlayRoots;

    std::vector<OverlayEntry> m_overlays;
    std::vector<OverlayRect> m_overlayRects;
    std::unordered_map<unsigned int, Rect> m_rects;
    std::vector<Element*> m_clickTargets;

    std::vector<HitTarget> m_targets;
    std::vector<FocusEntry> m_focusables;

    std::unordered_map<unsigned int, float> m_scroll;
    std::unordered_map<unsigned int, int> m_caret;
    std::unordered_map<unsigned int, bool> m_bools;
    std::unordered_map<unsigned int, float> m_floats;
    std::unordered_map<unsigned int, int> m_ints;

    unsigned int m_hoverId{0};
    unsigned int m_prevHoverId{0};
    unsigned int m_lastHoveredId{0};
    unsigned int m_activeId{0};
    unsigned int m_focusId{0};
    unsigned int m_editingId{0};
    unsigned int m_clickedId{0};
    unsigned int m_reportedFocusId{0};
    bool m_editing{false};

    static unsigned int Mix(unsigned int a, unsigned int b) {
        return a ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2));
    }

    float GetScroll(unsigned int id) const {
        auto it = m_scroll.find(id);
        return it == m_scroll.end() ? 0.0f : it->second;
    }

    void AssignIds(Element& e, unsigned int parentId, int index) {
        if (e.keyId != 0) e.resolvedId = e.keyId;
        else e.resolvedId = Mix(parentId, static_cast<unsigned int>(index) * 2654435761u ^ static_cast<unsigned int>(e.kind));
        for (size_t i = 0; i < e.children.size(); ++i) {
            AssignIds(e.children[i], e.resolvedId, static_cast<int>(i));
        }
    }

    void RecordRects(Element& e, bool includeOverlaySelf = false) {
        if (e.style.display == Display::None) return;
        if (e.isOverlay && !includeOverlaySelf) return;
        m_rects[e.resolvedId] = e.rect;
        for (auto& c : e.children) {
            if (c.isOverlay) continue;
            RecordRects(c);
        }
    }

    void CollectOverlays(Element& e) {
        for (auto& c : e.children) {
            if (c.isOverlay) {
                m_overlays.push_back(OverlayEntry{&c, &e, e.rect});
            } else {
                CollectOverlays(c);
            }
        }
    }

    // Child traversal in paint order: ascending zIndex, stable on tree order.
    // Layout keeps using children in tree order; only paint/hit/focus reorder.
    template <typename Fn>
    static void ForEachChildInOrder(Element& e, Fn&& fn) {
        bool hasZ = false;
        for (const auto& c : e.children) {
            if (c.style.zIndex != 0) { hasZ = true; break; }
        }
        if (!hasZ) {
            for (auto& c : e.children) fn(c);
            return;
        }
        std::vector<Element*> order;
        order.reserve(e.children.size());
        for (auto& c : e.children) order.push_back(&c);
        std::stable_sort(order.begin(), order.end(), [](const Element* a, const Element* b) {
            return a->style.zIndex < b->style.zIndex;
        });
        for (Element* c : order) fn(*c);
    }

    template <typename Fn>
    static void ForEachChildInOrder(const Element& e, Fn&& fn) {
        bool hasZ = false;
        for (const auto& c : e.children) {
            if (c.style.zIndex != 0) { hasZ = true; break; }
        }
        if (!hasZ) {
            for (const auto& c : e.children) fn(c);
            return;
        }
        std::vector<const Element*> order;
        order.reserve(e.children.size());
        for (const auto& c : e.children) order.push_back(&c);
        std::stable_sort(order.begin(), order.end(), [](const Element* a, const Element* b) {
            return a->style.zIndex < b->style.zIndex;
        });
        for (const Element* c : order) fn(*c);
    }

    void CollectOverlays(Element& e, Element* parent, const Rect& parentRect) {
        for (auto& c : e.children) {
            if (c.isOverlay) m_overlays.push_back(OverlayEntry{&c, parent, parentRect});
            else CollectOverlays(c, parent, parentRect);
        }
    }

    Rect ResolveAnchor(const Element& ov, const OverlayEntry& entry) const {
        if (!ov.anchorKey.empty()) {
            auto it = m_rects.find(HashKey(ov.anchorKey));
            if (it != m_rects.end()) return it->second;
        }
        if (entry.parent) return entry.parentRect;
        return Rect{0.0f, 0.0f, 0.0f, 0.0f};
    }

    void ResetInteraction(Element& e) {
        e.interaction = InteractionState{};
        for (auto& c : e.children) ResetInteraction(c);
    }

    static bool IsInteractive(const Element& e) {
        return e.kind == Kind::Input || e.onPress != nullptr || e.onDrag != nullptr ||
               e.canFocus || e.style.scrollY || e.onHover != nullptr || e.onAdjust != nullptr;
    }

    void CollectFocusIds(const Element& e, std::vector<unsigned int>& out) const {
        if (e.style.display == Display::None) return;
        if ((e.canFocus || e.kind == Kind::Input) && !e.disabled) out.push_back(e.resolvedId);
        ForEachChildInOrder(e, [&](const Element& c) {
            if (c.isOverlay) return;
            CollectFocusIds(c, out);
        });
    }

    void CollectTargets(Element& e, const Rect& clipIn, bool topLayer, Element* scrollAnc) {
        if (e.style.display == Display::None) return;
        Rect clip = clipIn;
        if (e.style.overflow == Overflow::Hidden || e.style.scrollY) {
            clip = clip.intersect(e.rect);
        }
        if (IsInteractive(e) && !e.disabled) {
            m_targets.push_back(HitTarget{&e, clip, topLayer, scrollAnc});
        }
        if ((e.canFocus || e.kind == Kind::Input) && !e.disabled) {
            m_focusables.push_back(FocusEntry{e.resolvedId, &e, scrollAnc});
        }
        Element* nextScroll = e.style.scrollY ? &e : scrollAnc;
        ForEachChildInOrder(e, [&](Element& c) {
            if (c.isOverlay) return;
            CollectTargets(c, clip, topLayer, nextScroll);
        });
    }

    Element* FindById(unsigned int id) {
        if (id == 0) return nullptr;
        for (auto& t : m_targets) if (t.el->resolvedId == id) return t.el;
        for (auto& f : m_focusables) if (f.id == id) return f.el;
        return nullptr;
    }

    static void CaretPosition(const std::string& fontId, int fontSize, const std::string& text, int caret, float maxWidth, bool wrap, int& outLine, float& outX, int weight = 0, bool italic = false) {
        if (caret < 0) caret = 0;
        if (caret > static_cast<int>(text.size())) caret = static_cast<int>(text.size());
        const std::string visible = text.substr(0, static_cast<size_t>(caret));
        int line = 0;
        size_t lineStart = 0;
        for (size_t i = 0; i < visible.size(); ++i) {
            if (visible[i] == '\n') {
                ++line;
                lineStart = i + 1;
                continue;
            }
            if (wrap && maxWidth > 0.0f && i > lineStart) {
                std::string seg = visible.substr(lineStart, i - lineStart + 1);
                float w = 0.0f;
                platform::FontManager::MeasureSized(fontId, fontSize, seg.c_str(), &w, nullptr, 0.0f, false, weight, italic);
                if (w > maxWidth) {
                    ++line;
                    lineStart = i;
                }
            }
        }
        std::string tail = visible.substr(lineStart);
        float w = 0.0f;
        if (!tail.empty()) {
            platform::FontManager::MeasureSized(fontId, fontSize, tail.c_str(), &w, nullptr, 0.0f, false, weight, italic);
        }
        outLine = line;
        outX = w;
    }

    bool ProcessEditing(Element& el) {
        const bool multiline = el.multiline;
        char* buf = el.editBuffer;
        const size_t cap = el.editCapacity;
        size_t len = strlen(buf);
        int& caretRef = m_caret[el.resolvedId];
        int caret = (std::max)(0, (std::min)(caretRef, static_cast<int>(len)));
        bool changed = false;

        auto insertChar = [&](char c) {
            if (len + 1 >= cap) return;
            if (el.numericOnly && !(std::isdigit(static_cast<unsigned char>(c)) || c == '-' || c == '.')) return;
            memmove(buf + caret + 1, buf + caret, len - static_cast<size_t>(caret) + 1);
            buf[caret] = c;
            ++caret;
            ++len;
            changed = true;
        };

        for (char c : platform::Input::textQueue) insertChar(c);

        if (platform::Input::keyBackspace) {
            if (caret > 0) {
                memmove(buf + caret - 1, buf + caret, len - static_cast<size_t>(caret) + 1);
                --caret;
                --len;
                changed = true;
            }
        }
        if (platform::Input::keyDelete) {
            if (caret < static_cast<int>(len)) {
                memmove(buf + caret, buf + caret + 1, len - static_cast<size_t>(caret));
                --len;
                changed = true;
            }
        }
        if (platform::Input::keyLeft && caret > 0) --caret;
        if (platform::Input::keyRight && caret < static_cast<int>(len)) ++caret;

        if (platform::Input::keyEnter) {
            if (multiline && platform::Input::keyShift) {
                insertChar('\n');
            } else {
                m_editing = false;
                m_editingId = 0;
                platform::Input::isEditing = false;
            }
        } else if (platform::Input::keyEscape || platform::Input::navCancel) {
            m_editing = false;
            m_editingId = 0;
            platform::Input::isEditing = false;
        } else if (platform::Input::keyTab) {
            m_editing = false;
            m_editingId = 0;
            platform::Input::isEditing = false;
        }

        caretRef = caret;
        if (changed && el.onChange) el.onChange();
        return changed;
    }

    void PaintInput(Element& e, const Visual& v, const Rect& content) {
        const std::string& fontId = layout::EffectiveFont(e);
        const int fontSize = layout::EffectiveFontSize(e);
        const int fontWeight = layout::EffectiveFontWeight(e);
        const float lh = layout::LineHeight(fontId, fontSize, fontWeight, e.style.italic);

        const char* raw = e.editBuffer ? e.editBuffer : "";
        std::string displayed;
        if (e.passwordMask) displayed.assign(strlen(raw), '*');
        else displayed = raw;

        CRGBA textCol = v.textColor;
        const bool empty = displayed.empty();
        const bool focused = e.resolvedId == m_focusId;
        const bool isEditing = m_editing && e.resolvedId == m_editingId;

        Rect textRc = content;
        if (e.hideText) {
            // Custom-painted input (e.g. OTP): still draw caret only.
        } else if (!e.multiline) {
            // Single line, vertically centered.
            if (empty && !e.placeholderText.empty()) {
                draw::Text(textRc, e.placeholderText.c_str(), fontId, fontSize, token::muted_foreground(),
                    draw::TextLeft | draw::TextVCenter | draw::TextEllipsis, v.opacity, fontWeight, e.style.italic);
            } else if (!empty) {
                draw::Text(textRc, displayed.c_str(), fontId, fontSize, textCol,
                    draw::TextLeft | draw::TextVCenter | draw::TextEllipsis, v.opacity, fontWeight, e.style.italic);
            }
        } else {
            if (empty && !e.placeholderText.empty()) {
                draw::Text(textRc, e.placeholderText.c_str(), fontId, fontSize, token::muted_foreground(),
                    draw::TextLeft | draw::TextWrap, v.opacity, fontWeight, e.style.italic);
            } else if (!empty) {
                draw::Text(textRc, displayed.c_str(), fontId, fontSize, textCol,
                    draw::TextLeft | draw::TextWrap, v.opacity, fontWeight, e.style.italic);
            }
        }

        if (isEditing && !e.hideText && ((GetTickCount() / 500u) % 2u == 0u)) {
            int caret = 0;
            auto it = m_caret.find(e.resolvedId);
            if (it != m_caret.end()) caret = it->second;
            int caretLine = 0;
            float caretX = 0.0f;
            CaretPosition(fontId, fontSize, e.multiline ? raw : displayed, caret, content.width(), e.multiline, caretLine, caretX, fontWeight, e.style.italic);
            float cx = content.left + caretX + 1.0f;
            float cy = e.multiline ? (content.top + static_cast<float>(caretLine) * lh) : (content.top + (content.height() - lh) * 0.5f);
            if (cx > content.right - 2.0f) cx = content.right - 2.0f;
            draw::Rect(Rect{cx, cy, cx + 1.5f, cy + lh}, textCol, v.opacity);
        }
        (void)focused;
    }

    void PaintNode(Element& e, const Rect& parentClip, CRGBA inheritedText, float parentOpacity = 1.0f) {
        if (e.style.display == Display::None) return;

        const Visual v = ResolveVisual(e, e.interaction, inheritedText);
        const Rect rc = e.rect;
        if (rc.empty()) return;

        const float opacity = (std::max)(0.0f, (std::min)(1.0f, v.opacity * parentOpacity));
        if (opacity <= 0.0f) return;

        // Backdrop blur goes before the shadow so the element's own shadow is not
        // captured into the blurred backdrop. Overlays apply their backdrop in
        // EndFrame (full-screen for modal, own rect otherwise).
        if (e.style.backdropBlur > 0.0f && !e.isOverlay) {
            draw::BackdropBlur(rc, v.radius, e.style.backdropBlur, opacity);
        }

        // Foreground blur: paint the element's own content into an offscreen
        // target, then composite it back through the blur kernel.
        const bool contentBlur = e.style.blur > 0.0f &&
            platform::Renderer::BeginElementBlur(rc.toCRect(), e.style.blur);

        if (v.shadow.blur > 0.0f && v.shadow.color.a > 0) {
            draw::Shadow(rc, v.radius, v.shadow.offsetY, v.shadow.color, v.shadow.blur, opacity);
        }
        if (v.background.a > 0) {
            draw::RoundedRect(rc, v.background, v.radius, opacity);
        }
        if (v.borderWidth > 0.0f && v.borderColor.a > 0) {
            draw::RoundedBorder(rc, v.borderColor, v.radius, v.borderWidth, opacity);
        }

        const Rect content = rc.inset(e.style.padding.left, e.style.padding.top, e.style.padding.right, e.style.padding.bottom);
        Rect contentClamped = content;
        if (contentClamped.right < contentClamped.left) contentClamped.right = contentClamped.left;
        if (contentClamped.bottom < contentClamped.top) contentClamped.bottom = contentClamped.top;

        const bool clips = e.style.overflow == Overflow::Hidden || e.style.scrollY;
        Rect childClip = parentClip;
        if (clips) {
            childClip = parentClip.intersect(contentClamped);
            draw::PushClip(childClip);
        }

        if (e.kind == Kind::Text) {
            const std::string& fontId = layout::EffectiveFont(e);
            const int fontSize = layout::EffectiveFontSize(e);
            const int fontWeight = layout::EffectiveFontWeight(e);
            if (e.glyphCodepoint != 0) {
                unsigned glyphFlags = draw::TextCenter | draw::TextVCenter;
                draw::Glyph(contentClamped, e.glyphCodepoint, fontId, fontSize, v.textColor, glyphFlags, opacity);
            } else if (e.style.textSource == TextSource::Native) {
                unsigned flags = draw::TextLeft;
                if (e.style.textAlign == TextAlign::Center) flags = draw::TextCenter;
                else if (e.style.textAlign == TextAlign::Right) flags = draw::TextRight;
                if (e.style.wrapText) flags |= draw::TextWrap;
                draw::NativeText(contentClamped, e.text.c_str(), e.style.gameFont, fontSize, v.textColor, flags, opacity);
                platform::FontManager::RenderNativePending();
            } else {
                unsigned flags = draw::TextLeft;
                if (e.style.textAlign == TextAlign::Center) flags = draw::TextCenter;
                else if (e.style.textAlign == TextAlign::Right) flags = draw::TextRight;
                if (e.style.wrapText) flags |= draw::TextWrap;
                if (e.style.truncate) flags |= draw::TextEllipsis | DT_SINGLELINE;
                draw::Text(contentClamped, e.text.c_str(), fontId, fontSize, v.textColor, flags, opacity, fontWeight, e.style.italic);
            }
        } else if (e.kind == Kind::Image) {
            CRGBA tint = e.imageTint;
            tint.a = static_cast<unsigned char>(tint.a * opacity);
            platform::DrawImage(e.imageId, contentClamped.toCRect(), tint, e.imageFit);
        } else if (e.kind == Kind::Input) {
            Visual iv = v;
            iv.opacity = opacity;
            PaintInput(e, iv, contentClamped);
        }

        if (e.onPaint) {
            e.onPaint(contentClamped, e.interaction);
        }

        // Scroll indicator is a functional affordance, token-driven.
        if (e.style.scrollY && e.scrollMax > 0.0f && e.scrollContentHeight > 0.0f) {
            const float trackH = contentClamped.height();
            if (trackH > 0.0f) {
                const float thumbH = (std::max)(16.0f, trackH * (trackH / e.scrollContentHeight));
                const float offset = (std::max)(0.0f, (std::min)(GetScroll(e.resolvedId), e.scrollMax));
                const float t = offset / e.scrollMax;
                const float thumbY = contentClamped.top + t * (trackH - thumbH);
                const CRGBA thumb = token::with_alpha(token::muted_foreground(), 140);
                draw::RoundedRect(Rect{contentClamped.right - 4.0f, thumbY, contentClamped.right, thumbY + thumbH}, thumb, 2.0f);
            }
        }

        ForEachChildInOrder(e, [&](Element& c) {
            if (c.isOverlay) return;
            PaintNode(c, clips ? childClip : parentClip, v.textColor, opacity);
        });

        if (clips) {
            draw::PopClip();
        }
        if (contentBlur) {
            platform::Renderer::EndElementBlur();
        }
    }
};

inline void Element::render() {
    Runtime::Get().Submit(std::move(*this));
}

inline float MouseX() { return platform::Input::mousePos.x; }
inline float MouseY() { return platform::Input::mousePos.y; }

namespace state {

inline bool GetBool(const std::string& key, bool def = false) { return Runtime::Get().GetBool(key, def); }
inline void SetBool(const std::string& key, bool value) { Runtime::Get().SetBool(key, value); }
inline float GetFloat(const std::string& key, float def = 0.0f) { return Runtime::Get().GetFloat(key, def); }
inline void SetFloat(const std::string& key, float value) { Runtime::Get().SetFloat(key, value); }
inline int GetInt(const std::string& key, int def = 0) { return Runtime::Get().GetInt(key, def); }
inline void SetInt(const std::string& key, int value) { Runtime::Get().SetInt(key, value); }
inline bool ToggleBool(const std::string& key, bool def = false) {
    const bool next = !Runtime::Get().GetBool(key, def);
    Runtime::Get().SetBool(key, next);
    return next;
}

} // namespace state

} // namespace core
} // namespace sa_ui
