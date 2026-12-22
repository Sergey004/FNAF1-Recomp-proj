/**
 * ModRegistry.cpp: v2.188 — see include/ModRegistry.h and docs/MODS.md.
 *
 * Directory enumeration is the one platform-sensitive piece: the XDK
 * has no portable readdir, and the PC/offline build has no Mods\
 * directory to scan in practice. The scan therefore tries, in order:
 *   1. the Windows/XDK-style FindFirstFile on "game:\Mods\*.pak";
 *   2. the POSIX opendir/readdir (offline/PC builds only).
 * Either path feeds the same ProbeMod()/bind logic, so behaviour is
 * identical on both. No enumeration at all (or an empty directory)
 * yields zero mods — the loader then behaves exactly as before.
 */

#include "ModRegistry.h"
#include "AppRegistry.h"
#include "AppModule.h"    // AppModule::Name() — AppRegistry.h only forward-declares it
#include "XdkCompat.h"   // Snprintf — XDK CRT predates C99 snprintf
#include <cstdio>
#include <cstring>

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
#include <io.h>          // _findfirst/_findnext — the XDK's directory walk
#else
#include <dirent.h>      // opendir/readdir (PC/offline only)
#endif

namespace fnaf {

static ModEntry s_mods[kMaxMods];
static i32      s_modCount = 0;
static i32      s_selected[kMaxMods];   // slot in s_mods, or -1 per module index
static const i32 kMaxModules = 8;

static u32 LoadBE32Local(const u8* p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

// Header-only probe (same 32-byte read the boot selector uses):
// magic + sane counts. No tables are parsed here.
static bool ProbeModHeader(const char* path, u32* numTex, u32* numSnd) {
    *numTex = 0; *numSnd = 0;
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    u8 hdr[32];
    const bool ok = sz >= 32 && fread(hdr, 1, 32, f) == 32 &&
                    LoadBE32Local(hdr) == 0x464E4146u;   // 'FNAF'
    fclose(f);
    if (!ok) return false;
    *numTex = LoadBE32Local(hdr + 8);
    *numSnd = LoadBE32Local(hdr + 12);
    // A mod that claims a million entries is corrupt, not creative.
    return *numTex > 0 && *numTex < 100000 && *numSnd < 100000;
}

static bool StartsWithCI(const char* a, const char* b) {
    while (*b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        ++a; ++b;
    }
    return true;
}

// Bind a mod file stem ("fnaf4_redmoon") to the module whose Name()
// it starts with ("fnaf4"). Returns the module index or -1. The
// longest matching Name() wins, so a hypothetical "fnaf" module
// could never steal a "fnaf4_*" mod.
static i32 BindStem(const char* stem) {
    i32 best = -1, bestLen = -1;
    for (i32 m = 0; m < AppRegistry_Count() && m < kMaxModules; ++m) {
        AppModule* mod = AppRegistry_Get(m);
        if (!mod) continue;
        const char* name = mod->Name();
        const i32 len = (i32)strlen(name);
        if (len > bestLen && StartsWithCI(stem, name) &&
            stem[len] == '_') {
            best = m; bestLen = len;
        }
    }
    return best;
}

static void AddMod(const char* fileName) {
    if (s_modCount >= kMaxMods) return;
    // ".pak" suffix, case-insensitive
    const i32 len = (i32)strlen(fileName);
    if (len <= 4) return;
    if (!(fileName[len-4] == '.' &&
          (fileName[len-3] == 'p' || fileName[len-3] == 'P') &&
          (fileName[len-2] == 'a' || fileName[len-2] == 'A') &&
          (fileName[len-1] == 'k' || fileName[len-1] == 'K'))) return;

    ModEntry& e = s_mods[s_modCount];
    memset(&e, 0, sizeof(e));
    Snprintf(e.path, sizeof(e.path), "game:\\Mods\\%s", fileName);
    Snprintf(e.stem, sizeof(e.stem), "%.*s", len - 4, fileName);
    e.moduleIndex = BindStem(e.stem);
    if (e.moduleIndex >= 0) {
        // label = stem after "<name>_" (fnaf4_redmoon -> redmoon)
        const char* name = AppRegistry_Get(e.moduleIndex)->Name();
        Snprintf(e.label, sizeof(e.label), "%s", e.stem + strlen(name) + 1);
    } else {
        Snprintf(e.label, sizeof(e.label), "%s", e.stem);
    }
    e.valid = ProbeModHeader(e.path, &e.numTex, &e.numSnd);
    if (!e.valid) printf("ModRegistry: skipping '%s' (bad pak header)\n", e.path);
    if (e.moduleIndex < 0)
        printf("ModRegistry: '%s' binds to no game (name it <game>_<label>.pak)\n", e.stem);
    ++s_modCount;
}

i32 ModRegistry_Scan() {
    s_modCount = 0;
    for (int i = 0; i < kMaxModules; ++i) s_selected[i] = -1;

#if defined(_XBOX) || defined(_XBOX360) || defined(_M_PPCBE)
    // XDK directory walk (the only enumeration the 360 CRT offers).
    // The C runtime's _findfirst returns the first match or -1; the
    // search handle is closed with _findclose when done.
    struct _finddata_t fd;
    long h = _findfirst("game:\\Mods\\*.pak", &fd);
    if (h >= 0) {
        do { AddMod(fd.name); } while (_findnext(h, &fd) == 0);
        _findclose(h);
    }
#else
    // PC/offline: no Mods\ directory in practice, but keep the code
    // honest — scan the same folder if a user puts one next to the exe.
    DIR* d = opendir("Mods");
    if (d) {
        struct dirent* de;
        while ((de = readdir(d)) != 0 && s_modCount < kMaxMods)
            AddMod(de->d_name);
        closedir(d);
    }
#endif

    i32 validBound = 0;
    for (int i = 0; i < s_modCount; ++i)
        if (s_mods[i].valid && s_mods[i].moduleIndex >= 0) ++validBound;
    printf("ModRegistry: %d mod file(s) in game:\\Mods, %d valid and bound\n",
           s_modCount, validBound);
    return validBound;
}

i32 ModRegistry_GetAll(ModEntry* out, i32 maxEntries) {
    if (!out || maxEntries <= 0) return 0;
    const i32 n = s_modCount < maxEntries ? s_modCount : maxEntries;
    for (i32 i = 0; i < n; ++i) out[i] = s_mods[i];
    return n;
}

i32 ModRegistry_ForModule(i32 moduleIndex, ModEntry* out, i32 maxEntries) {
    if (!out || maxEntries <= 0) return 0;
    i32 n = 0;
    for (int i = 0; i < s_modCount && n < maxEntries; ++i)
        if (s_mods[i].valid && s_mods[i].moduleIndex == moduleIndex)
            out[n++] = s_mods[i];
    return n;
}

const ModEntry* ModRegistry_Selected(i32 moduleIndex) {
    if (moduleIndex < 0 || moduleIndex >= kMaxModules) return 0;
    const i32 slot = s_selected[moduleIndex];
    return (slot >= 0 && slot < s_modCount) ? &s_mods[slot] : 0;
}

void ModRegistry_Select(i32 moduleIndex, const ModEntry* mod) {
    if (moduleIndex < 0 || moduleIndex >= kMaxModules) return;
    if (!mod) { s_selected[moduleIndex] = -1; return; }
    for (int i = 0; i < s_modCount; ++i)
        if (strcmp(s_mods[i].path, mod->path) == 0) {
            s_selected[moduleIndex] = i;
            return;
        }
    s_selected[moduleIndex] = -1;
}

const char* ModRegistry_SelectedPath(i32 moduleIndex) {
    const ModEntry* m = ModRegistry_Selected(moduleIndex);
    return m ? m->path : 0;
}

} // namespace fnaf
