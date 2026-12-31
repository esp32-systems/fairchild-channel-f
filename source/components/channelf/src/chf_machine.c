// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_machine.c
//      Purpose :   The Channel F : its memory, ports and frames.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      0000    The first ROM, 1K : drawing, the menu of games, and what cartridges use
//      0400    The second, 1K : Hockey and Tennis
//      0800    The cartridge (chf_cartridge.c)
//
//      There is no other memory, but for the F8's own 64 bytes and the picture's, which the CPU only gets at by its ports :
//
//          0   in      The console's buttons, bits 0-3
//              out     Bit 5 going on writes a pixel. Bit 6 on turns off the controllers
//          1   in      The right controller
//              out     Bits 6-7 are the pixel's colour, the other way up
//          4   in      The left controller
//              out     The pixel's column, the other way up
//          5   out     Bits 0-5 are its row, the other way up, and 6-7 the sound
//          20-27       In a few cartridges, their memory
//
//      The F8's ports are latches with their outputs joined to the pins, which are 0 for a 1. So what is read is a 1 where a 1 was written, or
//      something else pulls the pin down. A switch lets go of the pin when it is pushed, so a program reads a 1 for one that isn't.
//
//      The picture is 128 x 64 pixels of 2 bits. Those in columns 125 and 126 aren't seen : bit 1 of each says which 4 colours that row has.
//      Nothing interrupts the CPU, and it never waits. A frame is only a time, and the rows are drawn as the beam would get to them.
//
//      The clock is 7/16 of the picture's in America, where a frame is 264 lines, 60.5 a second. In Europe it is 2MHz, and 312 lines.
//

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "common_module.h"
#include "chf_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGE            (256)
#define PAGES           (256)
#define CART_PAGE       (CART_ADDRESS / PAGE)
#define BANK_PAGE       (0x30)                                                      // Where a write changes a cartridge's bank, to $3FFF
#define PALETTE_1       (125)                                                       // The columns that choose a row's colours
#define PALETTE_2       (126)

static const MCHMODEL models[MODELS] = {
    { "Channel F",ROM_FIRST,1789773,29568,448,896 },
    { "Channel F System II",ROM_FIRST_II,1789773,29568,448,896 },
    { "Channel F, European",ROM_FIRST_II,2000000,39936,640,1024 }
};
static const MCHROM romFiles[ROMS] = {
    { "sl31253.rom",ROM_MOST,false },{ "sl31254.rom",ROM_MOST,false },{ "sl90025.rom",ROM_MOST,true }
};
static const uint8_t colourMap[4][4] = { { 0,1,1,1 },{ 7,4,2,3 },{ 5,4,2,3 },{ 6,4,2,3 } }; // To chf_video.c's

static uint8_t roms[ROMS][ROM_MOST];
static bool hasROM[ROMS];
static uint8_t *vram;
static uint8_t *readPage[PAGES],*writePage[PAGES];
static uint8_t nothing[PAGE],dump[PAGE];                                            // Read, and written, where there is nothing
static int model = MODEL_F;
static const MCHMODEL *this = &models[MODEL_F];

static uint8_t latch[4];                                                            // Ports 0, 1, 4 and 5, as they were written
static uint32_t resets = 0;
static int64_t frameStart = 0;                                                      // The CPU's clocks, ever
static int64_t before = 0;                                                          // and up to this CPUExecute()

int CPUCyclesNow(void);
int64_t MCHClock(void) { return frameStart; }
int64_t KEEPINRAM(MCHNow)(void) { return before + CPUCyclesNow(); }
const MCHMODEL *MCHModel(int n) { return &models[n]; }
const MCHMODEL *MCHThis(void) { return this; }
const MCHROM *MCHROMFile(int n) { return &romFiles[n]; }
int MCHGetModel(void) { return model; }
bool MCHHasROM(int n) { return hasROM[models[n].first] && hasROM[ROM_GAMES]; }
int MCHFrameTime(void) { return (int)((int64_t)this->frame * 1000000 / this->clock); }
const uint8_t *MCHPicture(void) { return vram; }

// *******************************************************************************************
//
//                                      Memory and the ports
//
// *******************************************************************************************

/**
 * @brief      Work out what is where.
 */
static void _MakeMap(void) {
    const int inROM = ROM_MOST / PAGE;
    for (int p = 0;p < PAGES;p++) { readPage[p] = nothing;writePage[p] = dump; }
    for (int p = 0;p < inROM;p++) { readPage[p] = roms[this->first] + p * PAGE;readPage[inROM + p] = roms[ROM_GAMES] + p * PAGE; }
    for (int p = CART_PAGE;p < PAGES;p++) {
        uint8_t *memory = CARPage(p);
        if (memory != NULL) { readPage[p] = memory;if (CARIsRAM(p)) writePage[p] = memory; }
    }
}

static inline void _Write(uint16_t a,uint8_t data) {
    writePage[a >> 8][a & 255] = data;
    if ((a >> 12) == BANK_PAGE / 16 && CARSetBank(data)) _MakeMap();
}

uint8_t MCHPeek(uint16_t a) { return readPage[a >> 8][a & 255]; }
void MCHPoke(uint16_t a,uint8_t data) { if (readPage[a >> 8] != nothing) readPage[a >> 8][a & 255] = data; }

static uint8_t KEEPINRAM(_In)(uint8_t port) {
    const bool isOn = (latch[0] & 0x40) == 0;                                       // The controllers
    switch (port) {
        case 0: return latch[0] | (~CONRead(PAD_CONSOLE) & 0x0F);
        case 1: return latch[1] | (~CONRead(PAD_RIGHT) & (isOn ? 0xFF : 0x3F));     // (All but pull and push are always there.)
        case 4: return latch[2] | (isOn ? ~CONRead(PAD_LEFT) & 0xFF : 0);
        case 5: return latch[3];
    }
    return (port >= 0x20 && port < 0x28) ? CARIn(port) : 0;
}

static void KEEPINRAM(_Out)(uint8_t port,uint8_t data) {
    switch (port) {
        case 0:
            latch[0] = data;
            if (data & 0x20) vram[(~latch[3] & 63) * VRAM_WIDTH + (~latch[2] & 127)] = (~latch[1] >> 6) & 3;
            break;
        case 1: latch[1] = data;break;
        case 4: latch[2] = data;break;
        case 5:
            if ((latch[3] ^ data) & 0xC0) AUDWrite(SOUND_TONE,data >> 6,MCHNow());
            latch[3] = data;
            break;
        default: if (port >= 0x20 && port < 0x28) CAROut(port,data);
    }
}

#define CPU_READ8(a)            (readPage[(uint16_t)(a) >> 8][(a) & 255])
#define CPU_WRITE8(a,d)         _Write(a,d)
#define CPU_IN(p)               _In(p)
#define CPU_OUT(p,d)            _Out(p,d)
#define CPU_INTERRUPT_VECTOR()  (0)                                                 // Nothing interrupts
#include "cpu_execute.h"

void MCHGetDebugInfo(int n,char *buffer) {
    if (n == 0) sprintf(buffer,"IO\t%02X %02X %02X %02X",latch[0],latch[1],latch[2],latch[3]);
}

// *******************************************************************************************
//
//                                     Starting, and reset
//
// *******************************************************************************************

bool MCHInitialise(void) {
    #ifdef RUNTIME
    vram = calloc(1,VRAM_SIZE);
    #else
    vram = heap_caps_calloc(1,VRAM_SIZE,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    #endif
    if (vram == NULL) return false;
    memset(nothing,0xFF,PAGE);
    _MakeMap();
    return VIDInitialise();
}

void MCHSetROM(int n,const uint8_t *data) { if (data != NULL) { memcpy(roms[n],data,romFiles[n].size);hasROM[n] = true; } }

bool MCHSetModel(int n) {
    if (!MCHHasROM(n)) return false;
    model = n;this = &models[n];
    return true;
}

/**
 * @brief      The console's RESET button : it resets the CPU, and nothing else.
 */
void MCHPressReset(void) {
    resets++;
    CPUSetINT(false);CPUReset();
    memset(latch,0,sizeof(latch));                                                  // (Its ports are part of the CPU, and of the ROMs.)
    AUDWrite(SOUND_RESET,0,MCHNow());
}

void MCHReset(void) {
    memset(vram,0,VRAM_SIZE);
    CARReset();
    _MakeMap();
    MCHPressReset();
    VIDRedraw();
}

// *******************************************************************************************
//
//                                           A frame
//
// *******************************************************************************************

/**
 * @brief      Run the CPU to a time. It can take several goes, as the debugger may stop it.
 *
 * @return     false if it was reset on the way, or it is all being closed.
 */
static bool KEEPINRAM(_RunTo)(int64_t time) {
    const uint32_t was = resets;
    while (before < time) {
        const int ran = CPUExecute((int)(time - before));
        before += ran;_cpuCycles = 0;
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) return false;                                         // (The debugger ran nothing.)
        #endif
        if (resets != was) return false;
    }
    return true;
}

/**
 * @brief      Queue a row of the picture, as it is now.
 */
static void KEEPINRAM(_SendRow)(int row,bool all) {
    MCHLINE job;
    const uint8_t *from = vram + (row + SEEN_Y) * VRAM_WIDTH;
    const uint8_t *colours = colourMap[(from[PALETTE_2] & 2) | (from[PALETTE_1] >> 1)];
    job.row = row;job.all = all;
    for (int x = 0;x < SEEN_WIDTH;x++) job.pixels[x] = colours[from[SEEN_X + x]];
    VIDLine(&job);
}

void KEEPINRAM(MCHRunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const int64_t start = before;
    const bool all = draw && VIDStart();
    CONUpdate();
    for (int row = 0;row < SEEN_HEIGHT;row++) {
        if (!_RunTo(frameStart + (row + SEEN_Y) * this->row)) { frameStart = before;return; }
        if (draw) _SendRow(row,all);
    }
    if (draw) VIDEnd();
    if (!_RunTo(frameStart + this->frame)) { frameStart = before;return; }
    frameStart += this->frame;
    AUDAdvance(frameStart);
    MCHGetStatistics()->cycles += before - start;
}
