/**
 * PakText.h: pak text entries as displayable strings (v2.191)
 *
 * The font atlas is ASCII-only (glyphs 32..126, see include/font_atlas.h),
 * so a localized pak entry that is pure ASCII renders as-is, while any
 * non-ASCII UTF-8 / UTF-16LE entry is passed through a transliteration
 * table into ASCII. Cyrillic is mapped letter by letter; any other
 * non-ASCII character degrades to '?' (DrawText would skip it anyway).
 *
 * Callers keep a hardcoded English fallback: resolve a name through
 * PakText_Get(pak, name, fallback) and draw the returned string. The
 * returned pointer is a static buffer — copy it if it must outlive
 * the next call. Base paks ship zero text entries, so unmodded games
 * always see the fallback; a mod overlay replaces a name and the
 * localized text takes over (see docs/MODS.md, docs/LOCALIZATION.md).
 */

#ifndef FNAF_PAK_TEXT_H
#define FNAF_PAK_TEXT_H

#include "Types.h"

namespace fnaf {

class PakLoader;

// Resolve a named pak text entry to an ASCII display string, or
// `fallback` when the entry is missing / empty / the pak is null.
// UTF-8: ASCII bytes pass through, Cyrillic is transliterated,
// everything else becomes '?'. UTF-16LE: same rules per code unit.
// The returned pointer refers to a static buffer owned by this
// module (not thread-safe, like TextRenderer's DrawTextf buffer).
const char* PakText_Get(PakLoader* pak, const char* name,
                        const char* fallback);

} // namespace fnaf

#endif // FNAF_PAK_TEXT_H
