// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_module.h
//      Purpose :   The Fairchild Channel F.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine, and what goes with it. (The framework is the RCA Studio II emulator's.)
//

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "cpu_module.h"

enum { MODEL_F,MODEL_II,MODEL_PAL,MODELS };
enum { ROM_FIRST,ROM_GAMES,ROM_FIRST_II,ROMS };                                     // The first 1K, the second, and the later first

typedef struct {
    const char *name;
    int first;                                                                      // Its first ROM
    int clock;                                                                      // The CPU's, Hz
    int frame,row;                                                                  // The CPU's clocks in a frame, and in a row of the picture
    int tone;                                                                       // and in 8 of the television's lines
} MCHMODEL;

typedef struct {
    const char *file;
    int size;
    bool isOptional;
} MCHROM;

#define MCH_NORMAL      (100)                                                       // Speeds are percentages
#define MCH_MAX_SPEED   (1600)
#define MCH_MIN_SPEED   (25)
#define ROM_MOST        (0x0400)
#define ROM_DIRECTORY   "fairchild-channel-f"
#define VRAM_WIDTH      (128)
#define VRAM_HEIGHT     (64)
#define VRAM_SIZE       (VRAM_WIDTH * VRAM_HEIGHT)                                  // A byte for each pixel, though it has 2 bits

//
//      What is seen of the picture : the rest is behind the edges of the screen.
//
#define SEEN_X          (4)
#define SEEN_Y          (4)
#define SEEN_WIDTH      (102)
#define SEEN_HEIGHT     (58)
typedef struct {
    uint8_t row;                                                                    // 0-57
    bool all;                                                                       // Draw it even if it is the same
    uint8_t pixels[SEEN_WIDTH];                                                     // Numbers in chf_video.c's table
} MCHLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // The CPU's clocks, and microseconds
    uint32_t frames,drawn;
} MCHSTATISTICS;

//      chf_machine.c
bool MCHInitialise(void);                                                           // false if there isn't enough memory
const MCHROM *MCHROMFile(int rom);
void MCHSetROM(int rom,const uint8_t *data);
bool MCHHasROM(int model);                                                          // All that it needs
bool MCHSetModel(int model);                                                        // Then reset it. false if it has no ROM
int MCHGetModel(void);
const MCHMODEL *MCHModel(int model);
const MCHMODEL *MCHThis(void);                                                      // The one that it is
void MCHReset(void);                                                                // Turn it off, and on
void MCHPressReset(void);                                                           // The console's RESET button
void MCHRunFrame(bool draw);
int64_t MCHClock(void);                                                             // The CPU's clocks since the start, at the frame's start
int64_t MCHNow(void);                                                               // and now
int MCHFrameTime(void);                                                             // Microseconds
uint8_t MCHPeek(uint16_t address);                                                  // As the CPU sees it
void MCHPoke(uint16_t address,uint8_t data);                                        // Any of it, the ROM too
const uint8_t *MCHPicture(void);                                                    // The VRAM
void MCHGetDebugInfo(int n,char *buffer);                                           // A name, a tab and a value
//      chf_run.c
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int percent);                                                      // 0 is flat out
int MCHGetSpeed(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//      chf_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
bool VIDStart(void);                                                                // A frame : true if all of it is to be drawn
void VIDLine(const MCHLINE *l);
void VIDEnd(void);
//      chf_sound.c
enum { SOUND_TONE,SOUND_RESET };                                                    // 0-3, from port 5 ; silence
bool AUDInitialise(int sampleRate);
void AUDWrite(int what,uint8_t data,int64_t now);
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
void AUDSetOn(int on);                                                              // The menu's "Sound"
int AUDGetOn(void);
//      chf_cartridge.c
#define CART_ADDRESS    (0x0800)
#define CART_PLAIN      (0x10000 - CART_ADDRESS)                                    // The most without banks
#define CART_MOST       (0x40000)
#define CART_TITLE      (33)
#define CART_FIRST_BYTE (0x55)                                                      // The ROM looks for this
const char *CARCheck(uint8_t first,int32_t size);                                   // NULL, or what is wrong with a file
const char *CARInsert(const char *name);                                            // On the storage, "" for none. Then the machine is to be reset
const char *CARInsertData(const char *name,const uint8_t *data,int32_t size);       // Or one that has been read
uint8_t *CARPage(int page);                                                         // What is in 256 bytes of the memory, or NULL
bool CARIsRAM(int page);                                                            // and it can be written to
bool CARSetBank(uint8_t bank);                                                      // A write to $3000-$3FFF : true if it changes what is where
uint8_t CARIn(uint8_t port);                                                        // $20-$27 : the 1K x 1 RAM of Maze and Hangman
void CAROut(uint8_t port,uint8_t data);
void CARReset(void);                                                                // Turned off, and on
bool CARIsIn(void);
const char *CARWhere(void);                                                         // Its file, or ""
const char *CARTitle(void);
//      chf_controls.c
enum { PAD_LEFT = 0,PAD_RIGHT = 1,PAD_CONSOLE = 2,PADS = 3 };                       // The controllers, and the console's buttons
enum { PAD_GO_RIGHT = 1,PAD_GO_LEFT = 2,PAD_BACK = 4,PAD_FORWARD = 8,PAD_ANTICLOCKWISE = 16,PAD_CLOCKWISE = 32,PAD_PULL = 64,PAD_PUSH = 128 };
enum { BUTTON_TIME = 1,BUTTON_MODE = 2,BUTTON_HOLD = 4,BUTTON_START = 8 };          // 1 to 4
void CONUpdate(void);                                                               // Once a frame
uint8_t CONRead(int pad);                                                           // A bit is 1 for what is pushed, or down
void CONHold(int pad,uint8_t bits);                                                 // From control.py
bool CONAddHold(const char *spec);                                                  // -hold LU@1000-2000 : milliseconds. false if it isn't understood
void CONSetGamepad(int n,uint8_t bits);                                             // What a gamepad has
void CONSetSwap(int on);                                                            // The first gamepad is the left controller
int CONGetSwap(void);
