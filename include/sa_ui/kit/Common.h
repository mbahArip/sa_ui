#pragma once

#include "../core/Runtime.h"
#include "../core/Headless.h"
#include "../core/Draw.h"
#include "../token/Token.h"
#include "../token/Theme.h"
#include <string>

namespace sa_ui {
namespace kit {

using core::Element;

inline std::string LabelKey(const char* prefix, const char* label) {
    return std::string(prefix) + ":" + (label ? label : "");
}

inline std::string PtrKey(const char* prefix, const void* ptr) {
    return std::string(prefix) + ":" + std::to_string(reinterpret_cast<uintptr_t>(ptr));
}

inline std::string PtrLabelKey(const char* prefix, const void* ptr, const char* label) {
    return std::string(prefix) + ":" + (label ? label : "") + ":" + std::to_string(reinterpret_cast<uintptr_t>(ptr));
}

/// Basic themed text run (body font, base size, foreground).
inline Element ThemedText(const char* value) {
    return core::text(value ? value : "").font(token::font::body()).text_size(token::text::base());
}

} // namespace kit
} // namespace sa_ui
