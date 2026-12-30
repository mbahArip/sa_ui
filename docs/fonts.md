# Fonts and text

`sa_ui::platform::FontManager` renders text with Direct3D 9 `ID3DXFont` and falls back to
GTA's native `CFont`. Text is measured and drawn in screen pixels.

## Default stack

`sa_ui::Init()` calls `FontManager::LoadDefaultFont()`:

1. Uses **Source Sans Pro** (Google Fonts, SIL OFL) with 12 static faces — weights
   200/300/400/600/700/900, upright and italic.
2. Missing files download in a background thread into
   `%LOCALAPPDATA%\sa_ui\fonts\google\sourcesanspro` and are reused from cache on later
   launches.
3. While the download runs (or if it fails), the default falls back to `Segoe UI`, then
   `Arial`, then native GTA `CFont`. `BeginFrame()` polls and swaps the fallback for
   Source Sans Pro on the game thread when the cache is ready.

## Google Fonts by folder slug

Any family under [`google/fonts` `ofl/`](https://github.com/google/fonts/tree/main/ofl) can
be loaded by its folder slug. Only the requested weights and styles are downloaded.

```cpp
using sa_ui::platform::FontManager;

bool ready = FontManager::LoadGoogleFamily(
    "lato",                                       // ofl/ folder slug
    "display",                                    // sa_ui font id
    {{400, false}, {700, false}, {400, true}},    // weight + italic requests
    16);                                          // base pixel height

core::text("Hello").font("display").weight(700);
core::text("Hello").font("display").italic();
```

- **Pinned commit**: downloads use a pinned `google/fonts` commit so URLs stay
  reproducible. Pass a commit hash or `"main"` as the last argument to override. With
  `"main"`, metadata refreshes each launch (falling back to cached metadata offline).
- **Cache**: `%LOCALAPPDATA%\sa_ui\fonts\google\<slug>\` stores `METADATA-<commit>.pb` and
  the TTFs. Cache hits apply synchronously without network. Missing files download in the
  background while text falls back to the default font, then swap in on the game thread.
  Once a `fontId` is loaded, later calls with that id do nothing.
- **Face resolution**: `METADATA.pb` maps requests to files; each TTF's legacy GDI family
  and subfamily (name table IDs 1 and 2) become the D3DX face string plus weight and
  italic. `faceOverride` forces a specific family string.
- **Missing weights** snap to the nearest downloaded face in the same style; missing
  italic falls back to upright.
- **Variable fonts** (single file with `[wght]` in the name, e.g. `inter`) render the
  default instance only. `.weight()` cannot select variable axes. Static families support
  full weight selection.
- Invalid slugs, missing metadata or failed downloads leave the default font in place.

## Weight and italic

```cpp
core::text("Regular").render();                  // weight 400, upright
core::text("SemiBold").weight(600).render();
core::text("Bold").bold().render();              // weight 700
core::text("Italic").italic().render();
core::text("Bold Italic").weight(700).italic().render();
```

Source Sans Pro snaps requested weights to 200/300/400/600/700/900. Other loaded faces
pass weight and italic to `D3DXCreateFont` directly. Fonts are cached per
`id#height#weight#italic`. Native CFont text ignores weight and italic.

## Text AA

D3DX fonts are created at 2× height and drawn through a shared `ID3DXSprite` scaled 0.5×
with bilinear filtering (2×2 supersampling). Glyph atlases use `CLEARTYPE_QUALITY`, the
only D3DX9 quality that produces antialiased glyphs in practice. `MeasureSized` divides
the 2× metrics back to logical pixels and drawing snaps rect origins to whole pixels. If
sprite creation fails, fonts are created at 1× and drawn directly.

## Manual loading

```cpp
// File (.ttf / .otf). Resolves absolute path -> .asi dir -> game dir.
bool ok = sa_ui::platform::FontManager::LoadFromFile(
    "default",                     // font id
    "fonts/Inter-Medium.ttf",      // path
    "Inter",                       // face name inside the TTF
    16,                            // pixel height
    FW_SEMIBOLD,                   // weight
    "",                            // optional fallback face
    false                          // italic
);

// Installed system font
sa_ui::platform::FontManager::LoadSystem("default", "Segoe UI", 16, FW_NORMAL, false);
```

- `FontManager::SetUseCustomFont(false)` — force native CFont rendering.
- `FontManager::SetDefault("id")` — change the default font id.
- `FontManager::EnsureCustomFonts()` — try the bundled GTA-section fonts (`art.ttf` etc.).

## Native GTA text

`core::native_text("HEADER", GameFontStyle::Pricedown)` draws through GTA's CFont.
Styles: `Pricedown` (display), `Menu`, `Subtitle`, `Gothic` (default `Menu`). On any text
element, `.native()` forces CFont and `.custom()` forces D3DX.

| `GameFontStyle` | CFont style |
|---|---|
| `Pricedown` | `FONT_PRICEDOWN` |
| `Menu` | `FONT_MENU` |
| `Subtitle` | `FONT_SUBTITLES` |
| `Gothic` | `FONT_GOTHIC` |

`MeasureNative` and `DrawNative` calibrate CFont per style: Y from the 20px glyph cell, X
from the vanilla per-style X:Y ratio times resolution aspect. Width comes from
`CFont::GetStringWidth`, line count and wrapping from `CFont::GetNumberLines`. Native
text flushes in paint order via `FontManager::RenderNativePending()`.

## Wide glyphs

`FontManager::DrawGlyphW(fontId, height, wchar_t, rect, color, flags)` and
`MeasureGlyphW(fontId, height, wchar_t, &w, &h)` draw one PUA codepoint from an icon font.
`kit::Icon` and `Element::glyph()` use them.

## Device loss and shutdown

`FontManager::Init()` subscribes with explicit hook IDs `0x5A010011..13`:

- `d3dLostEvent` → `OnLostDevice()` for every font and the text sprite
- `d3dResetEvent` → `OnResetDevice()`
- `shutdownRwEvent` → `ReleaseFonts()` (frees resources; hooks stay registered)

`sa_ui::Shutdown()` removes the hooks, cancels and waits for in-flight downloads, releases
all `ID3DXFont`s and the sprite, and calls `RemoveFontResourceExA` for file-loaded and
Google Fonts faces.

## Licenses

Source Sans Pro (`fonts/OFL-SourceSansPro.txt`) is SIL OFL 1.1 (Paul D. Hunt / Adobe) and
downloads at runtime rather than shipping in the build. Families loaded through
`LoadGoogleFamily` keep their own license (usually SIL OFL; check the family's `OFL.txt`).
Lucide is ISC (`fonts/LUCIDE-LICENSE.txt`); Tabler Icons is MIT
(`fonts/TABLER-LICENSE.txt`).
