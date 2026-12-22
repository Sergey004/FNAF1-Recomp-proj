/**
 * ModRegistry.h: v2.188 — the Mod Loader's registry (see docs/MODS.md).
 *
 * A mod is a normal FNAF pak (magic 'FNAF', the same texture/sound
 * tables as a game bundle) placed in game:\Mods\, named after the game
 * it modds, e.g. game:\Mods\fnaf4_redmoon.pak. It is an OVERLAY: it
 * never replaces the base pak, it only overrides — by asset name — the
 * entries the base pak already has, and adds new entries the game can
 * then find by name. No mod code runs: there is nothing executable in
 * a pak, so a mod can only change art and audio.
 *
 * The registry is built once at boot (after AppRegistry_ScanPaks), by
 * scanning game:\Mods\. A mod is only usable when:
 *   * its header parses (magic + sane counts) — a header-only probe,
 *     like the boot selector's ProbePak;
 *   * its file stem starts with the target module's Name()
 *     (fnaf4_*, fnaf1_*, ...), case-insensitive — the binding rule.
 * Everything else (wrong name, broken header, duplicate stem) is
 * reported and skipped, never fatal.
 *
 * Selection: one mod per game, chosen at the boot selector (a "mods"
 * sub-list shown under the game rows when the game has mods). The
 * active choice is remembered in memory only (no save file) and
 * handed to PakLoader::SetOverlay() before the base pak loads.
 *
 * VS2010/C++03: no nullptr, no lambdas, no override keyword.
 */

#ifndef FNAF_MOD_REGISTRY_H
#define FNAF_MOD_REGISTRY_H

#include "Types.h"

namespace fnaf {

struct ModEntry {
    char path[128];     // game:\Mods\<file>.pak
    char stem[64];      // file name without ".pak"
    char label[64];     // stem with the "<game>_" prefix stripped,
                        // e.g. "redmoon" for fnaf4_redmoon
    i32  moduleIndex;   // AppRegistry index this mod binds to (-1 = none)
    bool valid;         // header probe passed
    u32  numTex;        // header counts (0 when !valid)
    u32  numSnd;
};

const i32 kMaxMods = 16;

// Scan game:\Mods\ and rebuild the registry. Always succeeds (an
// unreadable directory simply yields zero mods). Returns the number
// of valid, bound mods found.
i32 ModRegistry_Scan();

// All mods found (valid or not, for diagnostics). Returns the count;
// entries are written into out[] up to maxEntries.
i32 ModRegistry_GetAll(ModEntry* out, i32 maxEntries);

// Valid mods bound to moduleIndex, in scan order. Returns the count.
i32 ModRegistry_ForModule(i32 moduleIndex, ModEntry* out, i32 maxEntries);

// The mod selected for moduleIndex (0 = none). Set by the boot
// selector; cleared on every ModRegistry_Scan().
const ModEntry* ModRegistry_Selected(i32 moduleIndex);
void            ModRegistry_Select(i32 moduleIndex, const ModEntry* mod);

// Convenience: the selected mod's pak path for moduleIndex, or 0
// when none is selected (the PakLoader then runs with no overlay).
const char* ModRegistry_SelectedPath(i32 moduleIndex);

} // namespace fnaf

#endif // FNAF_MOD_REGISTRY_H
