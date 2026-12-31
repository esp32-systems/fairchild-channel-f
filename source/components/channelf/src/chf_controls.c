// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_controls.c
//      Purpose :   The controllers, and the console's buttons.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A controller is a handle with a knob on it, that goes eight ways, twists both ways, pulls up and pushes down : eight switches.
//      Players of one player games have the right one. It is a block of the keyboard, by where its keys are and not what is on them, or the arrows
//      and the keys at the bottom left. Both do the same.
//
//                              Left        Right       or
//          Forward, back       W, S        I, K        Up, down
//          Left, right         A, D        J, L        Left, right
//          Twist               Q, E        U, O        Z, X
//          Pull up             R           P           C
//          Push down           F           ;           Space
//
//      The console's buttons are 1 to 4 : TIME, MODE, HOLD and START.
//
//      Gamepads (input.c), control.py and -hold can hold them as well.
//

#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "chf_module.h"

#define MOST_HOLDS      (32)
#define SWITCHES        (8)
#define GAMEPADS        (2)

static const uint8_t keyCodes[PADS][SWITCHES] = {                                   // In the order of the bits
    { KEY_D,KEY_A,KEY_S,KEY_W,KEY_Q,KEY_E,KEY_R,KEY_F },
    { KEY_L,KEY_J,KEY_K,KEY_I,KEY_U,KEY_O,KEY_P,KEY_SEMICOLON },
    { KEY_1,KEY_2,KEY_3,KEY_4 }
};
static const uint8_t otherCodes[SWITCHES] = { KEY_RIGHT,KEY_LEFT,KEY_DOWN,KEY_UP,KEY_Z,KEY_X,KEY_C,KEY_SPACE };
static const char letters[PADS][SWITCHES+1] = { "RLDUACPF","RLDUACPF","1234" };     // In -hold

typedef struct { int pad;uint8_t bits;int from,to; } HOLD;                          // Milliseconds

static HOLD holds[MOST_HOLDS];
static int holdCount = 0;
static uint8_t down[PADS],held[PADS],gamepad[PADS];
static int swap = 0;

uint8_t KEEPINRAM(CONRead)(int pad) { return down[pad]; }
void CONHold(int pad,uint8_t bits) { held[pad] = bits; }
void CONSetGamepad(int n,uint8_t bits) { gamepad[n] = bits; }
void CONSetSwap(int on) { swap = on; }
int CONGetSwap(void) { return swap; }

bool CONAddHold(const char *spec) {
    char side,which;
    unsigned from,to;
    if (holdCount == MOST_HOLDS || sscanf(spec,"%c%c@%u-%u",&side,&which,&from,&to) != 4 || to <= from) return false;
    const char *sides = "LRB",*s = strchr(sides,side & ~0x20);                      // B is the console
    if (s == NULL) return false;
    const int pad = s - sides;
    const char *w = strchr(letters[pad],(which >= 'a') ? which & ~0x20 : which);
    if (w == NULL || *w == '\0') return false;
    holds[holdCount++] = (HOLD){ pad,1 << (w - letters[pad]),from,to };
    return true;
}

void CONUpdate(void) {
    const int now = (int)(MCHClock() * 1000 / MCHThis()->clock);
    for (int pad = 0;pad < PADS;pad++) {
        uint8_t bits = held[pad] | ((pad == PAD_CONSOLE) ? gamepad[pad] : gamepad[(pad == PAD_RIGHT) ^ (swap == 0)]);
        for (int i = 0;i < SWITCHES;i++) {
            const uint8_t code = keyCodes[pad][i];
            if ((code != 0 && KBDIsUSBKeyDown(code)) || (pad == PAD_RIGHT && KBDIsUSBKeyDown(otherCodes[i]))) bits |= 1 << i;
        }
        for (int i = 0;i < holdCount;i++) if (holds[i].pad == pad && now >= holds[i].from && now < holds[i].to) bits |= holds[i].bits;
        down[pad] = bits;
    }
}
