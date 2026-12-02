# FNAF-Recomp-FontPack 1.0 (starter bundle)

This is a redistributable *candidate* font bundle for the FNAF Xbox 360 Recomp project. It contains actual TTF/OTF files copied from installed open-font packages, license notices, and a mapping from the supplied Clickteam face inventory to candidate replacements.

## Important

- No Microsoft, Monotype, or Adobe proprietary font binaries are included.
- This pack does **not** claim every visual fallback is metrically identical. The CSV labels metric-compatible families separately from visual substitutes.
- Preserve the source face name, point size, weight/style flags, alignment and original layout metadata in the Recomp. Map only the physical font asset at rendering/build time.
- Generate atlases offline if preferred; the original font license still applies to the font files and potentially their modified forms. A glyph atlas is not an automatic licensing loophole.
- For any replacement, compare rendered screenshots at the original game resolution and test line wraps/baselines. The renderer's hinting/rasterization can change the result even when font metrics match.

## What's included

- `Fonts/Metric`: Liberation Sans / Serif / Mono and Liberation Sans Narrow. Liberation Sans and Serif are metric-compatible alternatives for Arial and Times New Roman respectively.
- `Fonts/General`: DejaVu Sans / Serif / Sans Mono and Noto Sans / Serif / Sans Mono.
- `Fonts/Display`: EB Garamond, Cinzel and Cinzel Decorative.
- `Fonts/Script`: Comic Neue and Lobster Two.
- `Fonts/Extras`: Roboto, Lato and PT Sans Narrow.
- `FONT-MAPPING.csv`: original face, use count, suggested replacement and confidence notes.
- `Tools/Get-OptionalFonts.ps1`: downloads additional Open Metric Fonts families and the Tsukurimashou OCR-A package from their upstream release sources.

## Key mapping recommendations

| Original | Included candidate | Notes |
|---|---|---|
| Arial | Liberation Sans | Metric-compatible family |
| Times New Roman | Liberation Serif | Metric-compatible family |
| Arial Narrow | Liberation Sans Narrow | Verify the exact line breaks in-game |
| Tahoma / Verdana / Nirmala UI / Wasco Sans | Noto Sans or DejaVu Sans | Visual fallback, not metric match |
| Consolas / Terminal / Fixedsys / Quartz MS | Noto Sans Mono or DejaVu Sans Mono | Scalable monospace; not bitmap/Consolas clone |
| Book Antiqua | EB Garamond | Visual serif fallback; Vellum is the metric-matched option |
| Trajan Pro 3 | Cinzel | Roman-inscription style analogue |
| Castellar | Cinzel Decorative | Decorative capital style analogue |
| Tekton Pro Ext | Comic Neue | Handwritten/cartoon fallback only |
| Edwardian Script ITC / Vladimir Script | Lobster Two Italic | Weak visual fallback; inspect before selecting |
| Tw Cen MT Condensed | PT Sans Narrow | Visual fallback; Zenith Condensed is metric-matched |
| Sitka Text | Noto Serif | Visual fallback; Baranof is metric-matched |

## Fonts intentionally not bundled

- **OCR A Extended / OCR A Std**: use the optional downloader. The Tsukurimashou Project says its OCR-A/OCR-B package is free to use, including in commercial applications.
- **LCD Solid**: excluded because the exact binary and redistribution grant for the inventory's face have not been established. Do not redistribute it just because a download mirror labels it "public domain/GPL".
- **5 Computers In Love**: the author's DaFont note says free for personal and commercial use, but this pack does not infer redistribution rights from that statement. Obtain the file from the author and review the included terms.
- Proprietary originals (e.g. Trajan Pro 3, Edwardian Script ITC, Tekton Pro Ext, Microsoft system faces) are not included.

## Adding the optional upstream fonts

Run `Tools/Get-OptionalFonts.ps1` in PowerShell on a machine with internet access. It downloads selected Open Metric Fonts release archives (OFL 1.1) and Tsukurimashou OCR-A/OCR-B. Read and retain the license files in each archive. The optional fonts are **not** already inside this ZIP.

## Original inventory count

The inventory names 29 unique faces. The 29th one, **Systemo Linotypeull**,
is the broken font name in FNAF World's data (the author typed `System` +
`o Linotype` + `ull`); the runtime cannot resolve it and falls back to
another face, so it has no real metrics to match.

## The Windows originals

`Windows/` holds the matching faces copied from `C:\Windows\Fonts` for
the build machine - see `Windows/README.md` and
`Windows/FONT-MAPPING-WINDOWS.csv`. Those are Microsoft/Monotype files:
they are **not** committed (the repository NOTICE), only the mapping and
the instructions are.

The atlas bake (`../tools/bake_font_atlas.sh`) resolves every face
through a `pick` helper: the **Windows original from `Windows/`** when
the system has it, the **free substitute from `Fonts/`** otherwise
(`FONT-MAPPING.csv` names the substitute for every face). So the atlas
bakes on any machine and uses the real Windows faces wherever the
system provides them. `Wasco Sans` (FNAF4's extras' animatronic names)
is not a standard Windows font, but the family is in `Windows/`
(`wscsn*.TTF`): the bake takes the **bold** file (`wscsnbd.TTF` — the
bank's entry has weight=700) and falls back to the free Noto Sans if the
family is missing.
