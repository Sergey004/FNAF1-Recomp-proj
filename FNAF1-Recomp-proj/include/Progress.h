/**
 * Five Nights at Freddy's 1 — Recompilation
 * Progress.h: persistent night-flow progress (v2.11)
 *
 * Replaces the old in-memory "SetUnlockedNight" placeholder. Mirrors the
 * original game's Ini object (frame title groups 30-43 / "next day"
 * groups 12-13), which stored exactly these values:
 *   level   — the night Continue starts (1..7; next uncompleted night)
 *   beatgame— Night 5 cleared  -> title star 1 + "6th night" button
 *   beat6   — Night 6 cleared  -> title star 2 + "custom night" button
 *   beat7   — Night 7 (custom) cleared -> title star 3
 *
 * Storage (v2.20/v2.23 two backends, gated by FNAF_LIVE_SAFE in Progress.cpp):
 *   default (no macro)  -> Xbox system XContent (content "freddy" + device
 *                          selector);
 *   FNAF_LIVE_SAFE      -> local "game:\save\freddy" next to the .xex.
 *   INI [freddy] section, values:
 *   level=...
 *   beatgame=...
 *   beat6=...
 *   beat7=...
 * File name: "freddy" (the original save name, NO extension) in both builds.
 */

#ifndef FNAF_PROGRESS_H
#define FNAF_PROGRESS_H

#include "Types.h"

namespace fnaf {

struct GameProgress {
    u32 magic;        // 'FNF1'
    u32 version;      // 1
    i32 nextNight;    // 1..7 — what Continue starts
    bool beat5;       // Night 5 complete  (star 1 + 6th night button)
    bool beat6;       // Night 6 complete  (star 2 + custom night button)
    bool beat7;       // Night 7 complete  (star 3)
    u32 checksum;     // sum of everything above (xor 0x5A5A5A5A)
};

class Progress {
public:
    // Fill defaults: night 1, nothing beaten.
    static void Reset(GameProgress& p);

    // Load save; true if a valid save was read into p.
    static bool Load(GameProgress& p);

    // Write save. True on success.
    static bool Save(const GameProgress& p);

    // v2.23: import a loose "freddy" save (game:\freddy or game:\save\freddy)
    // into the XContent save container. Called once at boot in the system
    // build; a no-op in the Live Safe build (which reads the loose file
    // directly and has no XContent). Returns true if a file was found+imported.
    static bool ImportSave();

    // v2.23: true when a valid loose "freddy" save exists to import (so the
    // front-end can prompt first). No-op/false in the Live Safe build.
    static bool HasLooseSave();

    // v2.50: resolve the storage device once up front. On a single-device
    // console (Slim with just the HDD — no MU slots) the selector silently
    // returns the HDD (no UI shown per XDK docs), so all later saves/mounts
    // never invoke XAM's UI pipeline mid-flow (that was the ACCESS_DENIED
    // storm after boxes). Call soon after boot, before any message box.
    // No-op in the Live Safe build.
    static void PrimeStorage();

    // v2.80: one-time migration into the per-module containers ("как миры
    // Minecraft"). A pre-v2.80 boot kept every module's file in the single
    // legacy container (FNAF1's "freddy" package); when the MODULE container
    // lacks its file but the legacy one has it, copy the bytes over. The
    // legacy copy stays (the F1 tile doubles as a full backup). Call from
    // the module's Load BEFORE its Progress load. No-op for FNAF1 files and
    // in the Live Safe build.
    static void MigrateLegacySave(const char* file);

    // Number of title-screen stars (0..3) implied by the flags.
    static i32 StarCount(const GameProgress& p);

    // ---- v2.14 achievements (separate file, same storage root) ----
    // The achievement-unlock bitmask is kept OUT of GameProgress so the
    // Delete-key progress wipe never clears it. Stored as fnaf_ach.ini
    // (key `unlocked=N`, bit i-1 = achievement id i unlocked). Backend follows
    // the same FNAF_LIVE_SAFE switch as Load/Save.
    static bool LoadAchieve(u32* bits);
    static bool SaveAchieve(u32 bits);

    // ---- v2.62: the FNAF2 achievement mask (fnaf2_ach.ini) ----
    // bits 0..9 = the FNAF2 add-on slots (spa ids 11..20); kept SEPARATE from
    // the FNAF1 mask so the two games never step on each other.
    static bool LoadAchieveF2(u32* bits);
    static bool SaveAchieveF2(u32 bits);

    // ---- v2.62: the FNAF2 save ("freddy2", the dump's own INI file) ----
    // Keys mirror the original Ini extension exactly: level (the night the
    // 6 AM screen saved = the NEXT night), cine (dream counter), turn
    // (minigame rotation), beatgame (an ending screen was reached — unlocks
    // the 6th night), beat6 (night 6 — unlocks custom), beat7 (custom with
    // all 20; never read by the dump, kept for fidelity), c1..c10 (challenge
    // beaten flags).
    struct GameProgressF2 {
        i32 level;        // 1..8 (the next night; the title caps 5 for Continue)
        i32 cine;
        i32 turn;
        bool beatgame;
        bool beat6;
        bool beat7;
        bool term;        // v2.74: the dump's INI "term" flag — READ only:
                          // the original never writes it (the date groups
                          // that would are unreachable), so the port does
                          // not write it either
        bool c[10];       // c1..c10 challenge flags
    };
    static void ResetF2(GameProgressF2& p);
    static bool LoadF2(GameProgressF2& p);      // false = no/fresh save
    static bool SaveF2(const GameProgressF2& p);
    static void WipeF2();                       // the title X-hold wipe

    // ---- v2.62: the FNAF3 save ("freddy3") — the dump writes level (the
    // next night, after the next-day increment) and cine. v2.63 adds the
    // full dump key set: the progression flags (beat6/4thstar/goodend are
    // the extras unlocks), the minigame chain (bb = balloons unlocked,
    // cake = the Mangle cake, k1..k4 = the four kids fed) and the four
    // cheats toggles the extras menu writes (fast/vents/hyper/nocams).
    struct GameProgressF3 {
        i32 level;    // 1..7 (the next night to play)
        i32 cine;     // the pending cutscene counter (0 = none yet)
        // v2.158: the dump's INI "beatgame" — the night-5 completion that
        // unlocks the 6th night row (the port used to derive it from the
        // level; the dump keeps it as its own key)
        bool beatgame;     // night 5 beaten (the 6th night row)
        bool beat6;       // night 6 beaten (jumpscares row + star 2)
        bool goodend;     // the Marion trigger fired (minigames row + star 3)
        bool fourthStar;  // night 6 beaten with no cheats on (star 4)
        bool bb;          // BB minigame done: balloons in every minigame
        bool cake;        // the Mangle cake taken (k-feeds possible)
        bool k1, k2, k3, k4;  // the kids fed (BB / Toy Chica / GFreddy / RWQ)
        bool fastNights;  // cheat: shorter nights
        bool ventProof;   // cheat: vents can't be sealed against you
        bool hyper;       // cheat: hyper Springtrap
        bool noCams;      // cheat: monitor disabled
        bool term;        // v2.74: the dump's INI "term" flag — READ only
                          // (never written; see GameProgressF2::term)
    };
    static void ResetF3(GameProgressF3& p);
    static bool LoadF3(GameProgressF3& p);
    static bool SaveF3(const GameProgressF3& p);

    // ---- v2.64: the FNAF4 save ("fn4") — the dump writes night (the
    // next night, after the night-win increment), scene (the cutscene
    // counter), beat5..beat8, the s1..s6 challenge-combo stars and the
    // cheat toggles (house map / fast nights / radar / blind mode /
    // insta foxy / mad freddy / all nightmare). ----
    struct GameProgressF4 {
        i32 night;        // 1..8 (the next night to play)
        i32 scene;        // the played cutscene counter (0 = none)
        bool beat5, beat6, beat7, beat8;
        bool s1, s2, s3, s4, s5, s6;
        bool test;
        bool cheatHouseMap, fastNights, cheatRadar;
        bool blindMode, instaFoxy, madFreddy, allNightmare;
    };
    static void ResetF4(GameProgressF4& p);
    static bool LoadF4(GameProgressF4& p);
    static bool SaveF4(const GameProgressF4& p);

    // ---- v2.65: the Sister Location save ("sl") — the dump writes INI
    // "sl" key `current` (the night), `intro`, `beat1` (Extras unlocked),
    // `beat3` (Custom unlocked), `keycard` (star 2), `endsceneno`,
    // `104` (star 4). The Warning-frame Delete wipes current/beat1/intro/
    // beat3/keycard/endsceneno. ----
    struct GameProgressSL {
        i32  current;     // the next night (1..5; the dump clamps 1..5)
        bool intro;       // the night-4 intro seen
        bool beat1;       // extras unlocked
        bool beat3;       // custom night unlocked
        bool keycard;     // star 2
        i32  endsceneno;
        bool star104;
    };
    static void ResetSL(GameProgressSL& p);
    static bool LoadSL(GameProgressSL& p);
    static bool SaveSL(const GameProgressSL& p);
    static void WipeSL();   // the Warning-frame Delete wipe

    // ---- v2.90: the FNAF World save ("fnafworld", own fnfw_save container).
    // Keys mirror the original's INI ("info" section, frame 1 "check"): the
    // C-Edition Save.c fields — Zone_Level (capped 3 by GetZone_Level),
    // Faz-Tokens, Last_Location (x/y), Chips/Bytes/Party arrays (step 4).
    struct GameProgressFW {
        i32  zoneLevel;   // 1..3 (Save.c SetZone_Level caps 3)
        i32  fazTokens;   // "Faz-Tokens"
        i32  lastX, lastY;// "Last_Location" (tile coords)
        i32  lastFrame;   // the frame the save was written from (router)
        // v2.91 blob v2: the party/inventory (the exe file-setup's counters)
        i32  party[4];    // the active four (character anim ids 0/12/13/14..)
        u32  chipsOwned;  // bitmask of collected chips (the chip chests)
        u32  chipsEq;     // 4 x 8-bit equipped chip id (0xFF = none)
        u32  bytesOwned;  // bitmask of collected bytes
        // v2.126: RPG quest flags — dialogue state, NPCs met, chests opened
        // beyond the per-chest bitmask (kept separately for the per-chest art).
        u32  questFlags;  // bitmask: bit 0 = talked to Freddy's Dad, etc.
        i32  dialogueSeen;// last dialogue id shown (for repeat guards)
    };
    static void ResetFW(GameProgressFW& p);
    // v2.158: the file setup's THREE slots (the dump's frame 3 opens a
    // per-slot INI section when a slot is clicked, so each slot is its
    // own save).  slot 0 is the old single save (the v1/v2/v3 blobs
    // migrate into it).
    static bool LoadFW(GameProgressFW& p, int slot = 0);
    static bool SaveFW(const GameProgressFW& p, int slot = 0);
    static bool FWSlotUsed(int slot);
    static void WipeFW(int slot = 0);

    // v2.108 — Fury's Rage (the dump's title-screen counters: the three coin
    // counts c1/c2/c3, the "hard mode?" flag, the selected character and
    // the level). Container "fury_save".
    struct GameProgressFuryRage {
        i32 coins[3];      // the save's c1/c2/c3 counters
        i32 hardMode;      // the save's "hard mode?" (2 = the badge shows)
        i32 character;     // the selected character (0..3)
        i32 level;         // the level reached
        i32 playsel;       // the title selection ("playsel")
        static void Reset(GameProgressFuryRage& p);
        static bool Load(GameProgressFuryRage& p);
        static bool Save(const GameProgressFuryRage& p);
        static void Wipe();
    };

    // v2.108 — Freddy in Space 2 (the stage-select cursor). Container
    // "fis2_save".
    struct GameProgressFIS2 {
        i32 stageSel;      // the dump's stage-select counter
        static void Reset(GameProgressFIS2& p);
        static bool Load(GameProgressFIS2& p);
        static bool Save(const GameProgressFIS2& p);
        static void Wipe();
    };
};

} // namespace fnaf

#endif // FNAF_PROGRESS_H
