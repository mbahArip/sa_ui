# Fonts, text and images

Text uses Source Sans Pro, loaded and cached automatically by `sa_ui::Init()`. If the font is
not cached and cannot be downloaded, text falls back to `Segoe UI`, then `Arial`, then GTA's
native `CFont`. This page covers weight and italic, Google Fonts, manual font loading, native
GTA text and images. Renderer internals are at the end.

## Weight and italic

```cpp
core::text("Regular").render();                  // weight 400, upright
core::text("SemiBold").weight(600).render();
core::text("Bold").bold().render();              // weight 700
core::text("Italic").italic().render();
core::text("Bold Italic").weight(700).italic().render();
```

- `.weight(100..900)`, `.bold()` (700) and `.italic(bool)` work on any element with text.
- Default is weight 400, upright.
- Source Sans Pro snaps requested weights to 200/300/400/600/700/900.
- Other loaded faces pass weight and italic to `D3DXCreateFont` directly.
- Native CFont text ignores weight and italic.
- Fonts are cached per `id#height#weight#italic`.

## Google Fonts by folder slug

Load any family under [`google/fonts` `ofl/`](https://github.com/google/fonts/tree/main/ofl)
by its folder slug. Only the requested weights and styles are downloaded.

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

- `LoadGoogleFamily(slug, fontId, requests, height = 16, faceOverride = "", commit = "")`
  returns `true` when the family is ready now.
- If files are missing, it starts a background download and returns `false`. Text with that
  font id falls back to the default font until the download completes.
- Once a `fontId` is loaded, later calls with that id do nothing.
- Invalid slugs, missing metadata or failed downloads leave the default font in place.
- Family licenses stay with each family (usually SIL OFL; check the family's `OFL.txt` in the
  `google/fonts` repository).

### Cache

Downloaded files live in `%LOCALAPPDATA%\sa_ui\fonts\google\<slug>\`: `METADATA-<commit>.pb`
and the requested TTFs. Cache hits apply synchronously without network access. Missing files
download in the background, then swap in on the game thread in `BeginFrame()`.

### Pinned commit

Downloads use a pinned `google/fonts` commit so URLs stay reproducible. Pass a commit hash or
`"main"` as the last argument to override. With `"main"`, metadata refreshes each launch and
falls back to cached metadata when offline.

### Face resolution

`METADATA.pb` maps requested weights and styles to files. Each TTF's legacy GDI family and
subfamily (name table IDs 1 and 2) become the D3DX face string plus weight and italic.
`faceOverride` forces a specific family string.

### Missing weights

Unavailable weights snap to the nearest downloaded face in the same style. If the family has
no italic face, italic text falls back to upright.

### Variable fonts

A variable font is a single file with `[wght]` or similar axes in the name, e.g. `inter` or
`roboto`. It renders the default instance only; `.weight()` cannot select variable axes.
Static families support full weight selection.

## Manual font loading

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

`core::native_text("HEADER", GameFontStyle::Pricedown)` draws through GTA's CFont. Styles:
`Pricedown` (display), `Menu`, `Subtitle`, `Gothic` (default `Menu`). On any text element,
`.native()` forces CFont and `.custom()` forces D3DX.

| `GameFontStyle` | CFont style |
|---|---|
| `Pricedown` | `FONT_PRICEDOWN` |
| `Menu` | `FONT_MENU` |
| `Subtitle` | `FONT_SUBTITLES` |
| `Gothic` | `FONT_GOTHIC` |

## Images

Load a TXD texture into the image manager, then draw it with `core::image`:

```cpp
sa_ui::platform::ImageManager::LoadFromCurrentTxd("logo", "my_logo");
core::image("logo", sa_ui::platform::ImageFit::Contain);
```

- `LoadFromCurrentTxd(imageId, textureName)` reads from the currently active TXD dictionary
  and returns the `RwTexture*` (or `nullptr` if the texture is missing).
- `ImageFit::Stretch` (default), `Contain` and `Cover` control how the texture fills the
  element rect.
- `ImageManager::Unload(imageId)` frees one texture; `sa_ui::Shutdown()` frees them all.

## How fonts render

### Default stack

`sa_ui::Init()` calls `FontManager::LoadDefaultFont()`, which requests Source Sans Pro from
the `google/fonts` `ofl/sourcesanspro` folder: weights 200/300/400/600/700/900, upright and
italic (12 static faces). The cache lives in
`%LOCALAPPDATA%\sa_ui\fonts\google\sourcesanspro`.

### Caching and fallback

Missing files download in a background thread. While the download runs, or if it fails, the
default falls back to `Segoe UI`, then `Arial`, then native GTA `CFont`. `BeginFrame()` polls
and swaps the fallback for Source Sans Pro on the game thread when the cache is ready.

### Text anti-aliasing

D3DX fonts are created at 2× height with a full mipmap chain (`MipLevels = 0`) and drawn
through a shared `ID3DXSprite` scaled 0.5×. D3DXSprite enables linear mip filtering, so the
0.5× draw samples the box-filtered mip level (2×2 supersampling) instead of a single bilinear
tap. Glyph atlases use `CLEARTYPE_QUALITY`; in this D3DX9 path `ANTIALIASED_QUALITY` renders
monochrome glyphs.

`MeasureSized` divides the 2× metrics back to logical pixels, and drawing snaps rect origins
to whole pixels. If sprite creation fails, fonts are created at 1× and drawn directly.

### Character encoding

Text is drawn through ANSI APIs (`ID3DXFont::DrawTextA` and `CFont::PrintString`). Non-ASCII
characters, including UTF-8 punctuation such as em dashes, are not supported yet and can
render incorrectly. Text input accepts ASCII 32–126.

### Native CFont internals

`MeasureNative` and `DrawNative` calibrate CFont per style: Y from the 20px glyph cell, X from
the vanilla per-style X:Y ratio times resolution aspect. Width comes from
`CFont::GetStringWidth`; line count and wrapping come from `CFont::GetNumberLines`. Native
text flushes in paint order via `FontManager::RenderNativePending()`.

### Wide glyphs

`FontManager::DrawGlyphW(fontId, height, wchar_t, rect, color, flags)` and
`MeasureGlyphW(fontId, height, wchar_t, &w, &h)` draw one PUA codepoint from an icon font.
`kit::Icon` and `Element::glyph()` use them. The icon font list is in
[components.md](components.md#icons-and-prompts).

### Device loss and shutdown

`FontManager::Init()` subscribes with explicit hook IDs `0x5A010011..13`:

- `d3dLostEvent` → `OnLostDevice()` for every font and the text sprite
- `d3dResetEvent` → `OnResetDevice()`
- `shutdownRwEvent` → `ReleaseFonts()` (frees resources; hooks stay registered)

`sa_ui::Shutdown()` removes the hooks, cancels and waits for in-flight downloads, releases
all `ID3DXFont`s and the sprite, and calls `RemoveFontResourceExA` for file-loaded and Google
Fonts faces.

Font and icon licenses: [licenses.md](licenses.md).
