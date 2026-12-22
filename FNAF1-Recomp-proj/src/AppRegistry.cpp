/**
 * AppRegistry.cpp: v2.28 — the static module table (see AppRegistry.h).
 */

#include "AppRegistry.h"
#include "AppModules.h"
#include "FuryRageModule.h"
#include "FIS2Module.h"
#include "XdkCompat.h"   // Snprintf — XDK CRT predates C99 snprintf
#include <cstdio>

namespace fnaf {

static const i32 kModuleCount = 8;   // FNAF1, FNAF2, FNAF3, FNAF4, SL, FNAFWORLD, FURYS_RAGE, FIS2

static FNaF1Module s_fnaf1;
static FNaF2Module s_fnaf2;
static FNaF3Module s_fnaf3;
static FNaF4Module s_fnaf4;
static SLModule    s_sl;
static FNaFWorldModule s_fw;
static FuryRageModule s_fury;   // v2.108
static FIS2Module s_fis2;        // v2.108

static AppModule* const s_modules[kModuleCount] = {
    &s_fnaf1, &s_fnaf2, &s_fnaf3, &s_fnaf4, &s_sl, &s_fw, &s_fury, &s_fis2
};
static i32 s_active = 0;   // FNAF1 unless the pak scan says otherwise

i32 AppRegistry_Count() { return kModuleCount; }

AppModule* AppRegistry_Get(i32 index) {
    if (index < 0 || index >= kModuleCount) return 0;
    return s_modules[index];
}

AppModule* AppRegistry_Active() {
    return s_modules[s_active];
}

i32 AppRegistry_ActiveIndex() {
    return s_active;
}

void AppRegistry_SetActive(i32 index) {
    if (index >= 0 && index < kModuleCount) s_active = index;
}

// v2.29: soft pak scan. Only reads are performed (fopen/fclose probe) —
// a missing pak is a report, never an error.
void AppRegistry_ScanPaks(bool* found, i32 maxCount) {
    const i32 n = kModuleCount < maxCount ? kModuleCount : maxCount;

    for (i32 i = 0; i < n; ++i) {
        char path[128];
        Snprintf(path, sizeof(path), "game:\\%s", s_modules[i]->PakName());
        FILE* f = fopen(path, "rb");
        found[i] = (f != 0);
        if (f) fclose(f);
    }

    // Pick the active module: FNAF1 when its pak exists, otherwise the
    // first module whose pak was found; with nothing present FNAF1 stays
    // active so the core's missing-pak flow reports the usual way.
    i32 pick = 0;
    if (n > 0 && !found[0]) {
        pick = -1;
        for (i32 i = 1; i < n; ++i) {
            if (found[i]) { pick = i; break; }
        }
        if (pick < 0) pick = 0;
    }
    s_active = pick;
}

} // namespace fnaf
