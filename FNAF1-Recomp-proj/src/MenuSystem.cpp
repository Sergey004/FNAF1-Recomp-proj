/**
 * Five Nights at Freddy's 1 — Recompilation
 * MenuSystem.cpp: the title menu's logic
 *
 * v2.141: the stub screens (the night select and the two "[ZAGLUSHKA]"
 * placeholders) are GONE — they were never used. The title is the
 * original's own art (NEW GAME / CONTINUE / 6th night / Custom night);
 * night 7 (the custom night setup) is still reached through CONTINUE
 * after night 6, exactly like the original's row layout intends.
 */

#include "MenuSystem.h"
#include <cstdio>
#include <cstring>

namespace fnaf {

MenuSystem::MenuSystem()
    : m_screen(MENU_MAIN)
    , m_mainSelection(0)
    , m_selectedNight(1)
    , m_unlockedNight(1)
    , m_lastCompletedNight(0)
    , m_hasSave(false)
    , m_lastStartWasNewGame(false)
{
}

void MenuSystem::Init(i32 unlockedNight, i32 lastCompletedNight)
{
    m_unlockedNight = unlockedNight;
    if (m_unlockedNight < 1) m_unlockedNight = 1;
    if (m_unlockedNight > 7) m_unlockedNight = 7;
    m_lastCompletedNight = lastCompletedNight;
    m_hasSave = (lastCompletedNight > 0);
    m_screen = MENU_MAIN;
    m_mainSelection = 0;
    m_selectedNight = 1;
    m_lastStartWasNewGame = false;
}

void MenuSystem::Reset()
{
    m_screen = MENU_MAIN;
    m_mainSelection = 0;
    m_lastStartWasNewGame = false;
}

const char* MenuSystem::GetMainOptionLabel(int idx) const
{
    switch (idx) {
        case MENU_OPT_NEW_GAME:     return "New Game";
        case MENU_OPT_CONTINUE:     return "Continue";
        case MENU_OPT_DEV:          return "";        // hidden (no text)
        default:                    return "???";
    }
}

bool MenuSystem::IsMainOptionEnabled(int idx) const
{
    if (idx == MENU_OPT_CONTINUE) return m_hasSave;
    return true;
}

void MenuSystem::MoveMainSelection(int dir)
{
    // dir: -1 up, +1 down, skip disabled
    for (int i = 0; i < MENU_OPT_COUNT; ++i) {
        m_mainSelection += dir;
        if (m_mainSelection < 0) m_mainSelection = MENU_OPT_COUNT - 1;
        if (m_mainSelection >= MENU_OPT_COUNT) m_mainSelection = 0;
        if (IsMainOptionEnabled(m_mainSelection)) break;
    }
}

MenuAction MenuSystem::Update(const MenuInput& in)
{
    if (m_screen == MENU_MAIN) {
        if (in.up) MoveMainSelection(-1);
        else if (in.down) MoveMainSelection(1);

        if (in.confirm) {
            switch (m_mainSelection) {
                case MENU_OPT_NEW_GAME:
                    m_selectedNight = 1;
                    m_lastStartWasNewGame = true;   // v2.7.13: show the "ad"
                    return MENU_ACTION_START_NIGHT;
                case MENU_OPT_CONTINUE:
                    if (m_hasSave) {
                        m_lastStartWasNewGame = false;   // v2.7.13
                        // continue from next night
                        m_selectedNight = m_lastCompletedNight + 1;
                        if (m_selectedNight > 7) m_selectedNight = 7;
                        if (m_selectedNight < 1) m_selectedNight = 1;
                        return MENU_ACTION_START_NIGHT;
                    }
                    break;
                case MENU_OPT_DEV:
                    return MENU_ACTION_OPEN_DEV;   // v2.17: open the debug/dev menu
                default: break;
            }
        }
        // back does nothing on main
    }
    return MENU_ACTION_NONE;
}

} // namespace fnaf
