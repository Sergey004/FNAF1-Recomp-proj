# Integration notes for the Recomp renderer

1. Keep the extracted Clickteam font face name, point size, style flags, color, alignment and object geometry unchanged in the source metadata.
2. Resolve the physical font file through `FONT-MAPPING.csv` at build time or in the atlas-generation tool.
3. Prefer a real bold/italic face from this pack when present; do not synthesize these styles unless the original game does so.
4. Record per-face baseline offset, ascender/descender, advance widths and kerning adjustments in the renderer's font profile. A family-wide width match does not guarantee matching line-height or rasterization.
5. Generate glyph atlases offline and load them as textures on Xbox 360 if runtime font parsing is undesirable. Generate only the glyph repertoire actually needed by the game/localizations.
6. For pixel-oriented originals (Terminal, System, Fixedsys, Quartz MS, LCD Solid), these scalable fallbacks are only placeholders. A dedicated bitmap/segment asset will be closer than simply shrinking a vector font.

The files in `Fonts/` are candidate assets, not a mandate to ship all 65 files in the final XEX. Choose the actual subset after screenshot comparison.
