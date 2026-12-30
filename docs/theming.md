# Theming

`sa_ui::Theme` holds the shared visual tokens. `token::` getters read the active theme at call
time, so one `SetTheme()` call updates core defaults and kit components together.

## Override tokens

```cpp
sa_ui::Theme t = sa_ui::Theme::ZincDark();
t.radius = 10.0f;                       // derives sm/md/lg/xl/2xl/3xl/4xl
t.primary = CRGBA{16, 185, 129, 255};
t.space[4] = 10.0f;                     // space[4] is token::space::_2()
t.textBase = 16;
sa_ui::SetTheme(t);
```

For one subtree, use `ThemeScope`:

```cpp
{
    sa_ui::ThemeScope scope(sa_ui::Theme::ZincLight());
    // elements built inside this block read the light theme
}
```

## Token groups

| Group | Fields |
|---|---|
| Surfaces | `background/foreground`, `card/cardForeground`, `popover/popoverForeground` |
| Actions | `primary/primaryForeground`, `secondary/secondaryForeground` |
| Utility | `muted/mutedForeground`, `accent/accentForeground`, `destructive/destructiveForeground`, `success`, `warning` |
| Borders | `border`, `input`, `ring` |
| Charts | `chart1..chart5` through `token::chart(n)` |
| Sidebar | `sidebar/sidebarForeground/sidebarPrimary/sidebarPrimaryForeground/sidebarAccent/sidebarAccentForeground/sidebarBorder/sidebarRing` |
| Radius | `radius` → `none/sm(0.6)/md(0.8)/lg(1.0)/xl(1.4)/2xl(1.8)/3xl(2.2)/4xl(2.6)/full` |
| Spacing | `space[19]` (`_0,_0_5,_1,_1_5,_2,_2_5,_3,_3_5,_4,_5,_6,_7,_8,_9,_10,_12,_14,_16,_20`) and `unit(n)` |
| Shadow | `shadowSm/Md/Lg/Xl` (`blur`, `offsetY`, `color`) |
| Typography | `fontDefault/Heading/Mono/Icons`, `fontHeader/Label/Subtitle/StyledHeader`, `textXs/Sm/Base/Lg/Xl/Xl2` |
| Motion | `motionFast/Normal/Slow` in milliseconds |
| Behaviour | `slowTimeWhenOpen`, `timeScaleOnOpen`, `showBackdropOverlay`, `backdropOverlayCol`, `useGameDefaultCursor` |

## Presets

`Theme::ZincDark()` (default), `ZincLight()`, `SlateDark()`, `NeutralDark()`,
`Cyberpunk()`, `GtaV()`.

`GtaV()` is a Menyoo-style preset: square corners, translucent black panels and a white
selected row with black text (`primary` white, `primaryForeground` black).

![Theme tokens and presets in the demo](images/tokens.png)

## Token getters

- Colors: `token::background()`, `foreground()`, `card()`, `card_foreground()`, `popover()`,
  `popover_foreground()`, `primary()`, `primary_foreground()`, `secondary()`,
  `secondary_foreground()`, `muted()`, `muted_foreground()`, `accent()`,
  `accent_foreground()`, `destructive()`, `destructive_foreground()`, `success()`,
  `warning()`, `border()`, `input()`, `ring()`, `chart(n)`, and the `sidebar*` family.
- Helpers: `token::with_alpha(color, a)`, `token::mix(a, b, t)`.
- Scales: `token::radius::sm()`, `token::space::_2()`, `token::shadow::sm()`,
  `token::text::base()`, `token::font::body()`, `token::font::heading()`,
  `token::font::mono()`, `token::font::icons()`.

## Fonts and themes

`fontDefault`, `fontHeading` and `fontMono` all default to `"default"` (Source Sans Pro,
with system fallback). Set them to any font id you loaded through `FontManager`, including
families added with `LoadGoogleFamily`. See [fonts.md](fonts.md).

## Native CFont roles

`fontHeader` (Pricedown), `fontLabel` (Menu), `fontSubtitle` (Subtitle) and
`fontStyledHeader` (Gothic) select GTA CFont styles for native text. They do not affect
D3DX text.
