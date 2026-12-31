// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_video.c
//      Purpose :   Drawing the Channel F's picture.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine queues each row as the beam gets to it. A task on core 1 makes the display's lines from them, and the PC does it at once. A
//      row the same as it was in the last frame isn't drawn.
//
//      102 x 58 of the pixels are seen, each 4 of a television's lines (5 in Europe) and about 3/4 as wide as it is high. Here they are 9 x 12,
//      918 x 696 of the display, and black around them.
//
//      (The queue is from sam-coupe's sam_video.c.)
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "chf_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define PIXEL_X         (9)                                                         // The display's, in each
#define PIXEL_Y         (12)
#define PART_Y          (4)                                                         // Lines that are done at once
#define LEFT            ((DSP_WIDTH - SEEN_WIDTH * PIXEL_X) / 2)
#define TOP             ((DSP_HEIGHT - SEEN_HEIGHT * PIXEL_Y) / 2)

static volatile bool redraw = true;                                                 // The next frame, all of it
static MCHLINE *seen;                                                               // What is on the display

static const uint32_t colours[8] = {                                                // Black, white, red, green and blue, then the backgrounds : grey,
    0x101010,0xFDFDFD,0xFF3153,0x02CC5D,0x4B3FF3,0xE0E0E0,0x91FFA6,0xCED0FF         // green and blue
};

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static inline uint8_t *_Fill(uint8_t *to,uint32_t colour,int count) {
    for (;count > 0;count--) { *to++ = colour;*to++ = colour >> 8;*to++ = colour >> 16; }
    return to;
}

/**
 * @brief      Draw a row, if it isn't what is there already. Pixels that are the same are done together.
 */
static void KEEPINRAM(_Do)(const MCHLINE *l) {
    MCHLINE *was = &seen[l->row];
    if (!l->all && memcmp(was->pixels,l->pixels,SEEN_WIDTH) == 0) return;
    *was = *l;
    for (int part = 0;part < PIXEL_Y;part += PART_Y) {
        uint8_t *buffer = DSPRowBuffer(),*to = buffer + LEFT * DSP_BYTES_PER_PIXEL;
        for (int x = 0;x < SEEN_WIDTH;) {
            const int start = x;
            while (x < SEEN_WIDTH && l->pixels[x] == l->pixels[start]) x++;
            to = _Fill(to,colours[l->pixels[start]],(x - start) * PIXEL_X);
        }
        DSPRowOutput(buffer,LEFT * DSP_BYTES_PER_PIXEL,SEEN_WIDTH * PIXEL_X * DSP_BYTES_PER_PIXEL,TOP + l->row * PIXEL_Y + part,PART_Y);
    }
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
void VIDLine(const MCHLINE *l) { _Do(l); }
void VIDEnd(void) { }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS            (128)                                                       // More than a frame, and a power of 2
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static MCHLINE *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

void KEEPINRAM(VIDLine)(const MCHLINE *l) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    memcpy(&jobs[added % JOBS],l,sizeof(MCHLINE));
    SET(added,added + 1);
    if (added - GET(taken) >= WAKE_AT) _Wake();
}

void VIDEnd(void) { _Wake(); }

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(MCHLINE));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = _Allocate(SEEN_HEIGHT * sizeof(MCHLINE));
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }
bool VIDStart(void) { const bool all = redraw;if (all) redraw = false; return all; }
