# Licenses

## Icon fonts

- **Lucide** — ISC License. Bundled at `fonts/lucide.ttf`; license text in
  [`fonts/LUCIDE-LICENSE.txt`](../fonts/LUCIDE-LICENSE.txt). https://lucide.dev
- **Tabler Icons** — MIT License. Optional bundled font at `fonts/tabler-icons.ttf`; license
  text in [`fonts/TABLER-LICENSE.txt`](../fonts/TABLER-LICENSE.txt). https://tabler.io/icons

Icon codepoints are curated from lucide-static 1.96.0 and @tabler/icons-webfont 3.63.0.

## Default text font

**Source Sans Pro** is designed by Paul D. Hunt for [Adobe](https://adobe.com) and licensed
under the [SIL Open Font License 1.1](../fonts/OFL-SourceSansPro.txt). `sa_ui` downloads it
at runtime from Google Fonts and caches it locally; it is not redistributed in the build.

## Google Fonts families

Families loaded with `LoadGoogleFamily` keep their own licenses (usually SIL OFL; check the
`OFL.txt` in the family's folder in the
[`google/fonts` repository](https://github.com/google/fonts)). They are downloaded at runtime
and not bundled.
