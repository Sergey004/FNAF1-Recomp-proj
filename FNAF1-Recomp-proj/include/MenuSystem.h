/**
 * Five Nights at Freddy's 1 — Recompilation
 * MenuSystem.h: the title menu (the original's own art)
 *
 * v2.141: the stub screens (the night select and the two "[ZAGLUSHKA]"
 * placeholders) are GONE — they were never used. The title is the
 * original's art only; the hidden dev entry stays (Start+B opens it too).
 *
 * Xbox 360: XInput + D3D9 TextRenderer
 * PC: GetAsyncKeyState + printf fallback
 */

#ifndef FNAF_MENU_SYSTEM_H
#define FNAF_MENU_SYSTEM_H

#include "Types.h"

namespace fnaf {

class TextRenderer;

// ============================================================
//  Menu screens
// ============================================================
enum MenuScreen {
    MENU_MAIN = 0
};

enum MainMenuOption {
    MENU_OPT_NEW_GAME = 0,
    MENU_OPT_CONTINUE,
    MENU_OPT_DEV,        // hidden debug/dev entry (Start+B opens it too)
    MENU_OPT_COUNT
};

// ============================================================
//  Input snapshot for menu (edge-triggered)
// ============================================================
struct MenuInput {
    bool up;
    bool down;
    bool left;
    bool right;
    bool confirm; // A / START / Enter
    bool back;    // B / ESC
    MenuInput() : up(false), down(false), left(false), right(false), confirm(false), back(false) {}
};

// Result after Update
enum MenuAction {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_START_NIGHT, // start selected night
    MENU_ACTION_OPEN_DEV     // hidden debug/dev menu entry
};

// ============================================================
//  MenuSystem
// ============================================================
class MenuSystem {
public:
    MenuSystem();

    void Init(i32 unlockedNight = 1, i32 lastCompletedNight = 0);
    void Reset();

    // Feed input each tick (should be edge-triggered, caller handles debounce)
    MenuAction Update(const MenuInput& input);

    // Queries
    i32 GetSelectedNight() const { return m_selectedNight; }
    MenuScreen GetScreen() const { return m_screen; }
    i32 GetMainSelection() const { return m_mainSelection; }

    // For save emulation (placeholder)
    void SetUnlockedNight(i32 night) { m_unlockedNight = night; if(m_unlockedNight<1) m_unlockedNight=1; if(m_unlockedNight>7) m_unlockedNight=7; }
    void SetHasSave(bool has) { m_hasSave = has; }
    i32  GetUnlockedNight() const { return m_unlockedNight; }
    bool HasSave() const { return m_hasSave; }
    // v2.7.13: true when the last START_NIGHT came from "New Game"
    bool LastStartWasNewGame() const { return m_lastStartWasNewGame; }

private:
    MenuScreen m_screen;
    i32 m_mainSelection;      // 0 .. MENU_OPT_COUNT-1
    i32 m_selectedNight;      // night to start when ACTION_START_NIGHT
    i32 m_unlockedNight;      // max selectable night (1..7)
    i32 m_lastCompletedNight;
    bool m_hasSave;
    bool m_lastStartWasNewGame;   // v2.7.13: last START_NIGHT was "New Game"

    // Helpers
    void MoveMainSelection(int dir);
    const char* GetMainOptionLabel(int idx) const;
    bool IsMainOptionEnabled(int idx) const;
};

} // namespace fnaf

#endif // FNAF_MENU_SYSTEM_H
