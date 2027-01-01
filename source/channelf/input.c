// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, gamepads, and starting a cartridge
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Esc                Turn it off and on
//      Ctrl-F12                Turbo, on or off
//      Delete or Backspace     The console's RESET button
//
//      A gamepad is a controller : the stick or the pad is its eight ways, the bottom button pushes it down, the top one pulls it up, and the left
//      and right ones (or the shoulders) twist it. Select is the console's button 1, and Start its button 4.
//

#include "channelf.h"
#include "chf_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define GAMEPADS        (2)
#define DEAD            (64)                                                        // A stick this near its middle is there

static volatile bool turboWanted = false,resetWanted = false,clearWanted = false;
static const char *problem = "";

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    const bool isDebuggers = DBGIsStopped();
    DBGKeyPressed(code);
    if (isDebuggers) return;
    #endif
    if (code == KEY_DELETE || code == KEY_BACKSPACE) clearWanted = true;
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }
void INPRestart(void) { MCHReset(); }
const char *INPProblem(void) { return problem; }

bool INPStartFile(const char *name) {
    const char *p = CARInsert(name);
    problem = (p == NULL) ? "" : p;
    if (p != NULL) { LOG("%s : %s",name,p);return false; }
    if (name[0] != '\0') LOG("Cartridge : %s",CARTitle());
    INPRestart();
    return true;
}

static uint8_t _Gamepad(const HIDGAMEPAD *p) {
    if (p == NULL || !p->connected) return 0;
    const int x = (p->dx != 0) ? p->dx * 128 : p->lx,y = (p->dy != 0) ? p->dy * 128 : p->ly;
    return ((x > DEAD) ? PAD_GO_RIGHT : (x < -DEAD) ? PAD_GO_LEFT : 0) | ((y > DEAD) ? PAD_BACK : (y < -DEAD) ? PAD_FORWARD : 0) |
           ((p->buttons & (HIDPAD_X | HIDPAD_LB)) ? PAD_ANTICLOCKWISE : 0) | ((p->buttons & (HIDPAD_B | HIDPAD_RB)) ? PAD_CLOCKWISE : 0) |
           ((p->buttons & HIDPAD_Y) ? PAD_PULL : 0) | ((p->buttons & HIDPAD_A) ? PAD_PUSH : 0);
}

void INPUpdate(void) {
    uint8_t buttons = 0;
    for (int i = 0;i < GAMEPADS;i++) {
        const HIDGAMEPAD *p = HIDReadGamepad(i);
        CONSetGamepad(i,_Gamepad(p));
        if (p == NULL || !p->connected) continue;
        buttons |= ((p->buttons & HIDPAD_VIEW) ? BUTTON_TIME : 0) | ((p->buttons & HIDPAD_MENU) ? BUTTON_START : 0);
    }
    CONSetGamepad(PAD_CONSOLE,buttons);
    if (clearWanted) { clearWanted = false;MCHPressReset(); }
    if (turboWanted) { turboWanted = false;MCHSetSpeed(MCHGetSpeed() == 0 ? MCH_NORMAL : 0); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
