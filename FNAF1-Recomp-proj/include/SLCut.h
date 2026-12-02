/**
 * SLCut.h - GENERATED from the Sister Location dump, do not edit.
 *
 * The prologue (the dump's frame 16 "Night 4"): the stage counter
 * 0..16, the voice of every stage and the rule that advances it.
 * The game over's "4 continue" counter resumes the sequence at
 * the stage below (the dump's frame 16 group 97).
 *
 * Source: ctfak dump of "Sister Location" -
 * Events/frame_16_Night 4_events.txt.
 * VS2010/C++03.
 */
#ifndef FNAF_SLCUT_H
#define FNAF_SLCUT_H

namespace fnaf {

enum SLCutKind {
    SLCUT_VOICE = 0,      // the voice finished (System -6)
    SLCUT_TIMER = 1,      // a timer elapsed
    SLCUT_INPUT = 2,      // an input (System -7)
    SLCUT_END = 3         // the end of the sequence
};

struct SLCutStage {
    int         stage;     // the dump's stage number
    const char* voice;     // the voice to play ("" = none)
    int         kind;      // the SLCutKind that advances it
    int         timerMs;   // the timer (the raw dump ms)
};

static const SLCutStage SLCutStages[] = {
    { 0, "", 1, 5000 },
    { 1, "snd_Part01-A", 0, 0 },
    { 2, "snd_Part01-A", 0, 0 },
    { 3, "snd_Jingle 1 v2e", 0, 0 },
    { 4, "snd_Part01-B", 1, 2000 },
    { 5, "snd_Part02", 0, 0 },
    { 6, "snd_Part02", 0, 0 },
    { 7, "snd_Door-Me_64G_HD2-29635", 1, 5000 },
    { 8, "snd_Part03", 0, 0 },
    { 9, "snd_Part03", 2, 0 },
    { 11, "", 1, 5000 },
    { 12, "snd_Part04", 1, 5000 },
    { 13, "snd_SWITCHES_SWITCH__WK019502", 1, 10000 },
    { 14, "", 1, 30000 },
    { 15, "", 1, 150000 },
};
static const int SLCutStageCount = 15;
static const int SLCutResumeStage = 11;

} // namespace fnaf

#endif // FNAF_SLCUT_H
