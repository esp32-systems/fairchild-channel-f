// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_sound.c
//      Purpose :   The Channel F's sound.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      There are three tones, made from the bits of the television's line counter : 1000Hz and 500Hz, and one of two pulses of 2ms every
//      16ms, which is heard as 120Hz. Each starts loud, when port 5 changes to it, and dies away as a capacitor empties, to a half every 9ms. So a program
//      that wants a long note turns it off and on.
//
//      The machine puts each change in a queue with its time, and the sound's own task does it that much later. Times here are in the
//      CPU's clocks. (The queue is from mz-700's mz_sound.c.)
//

#include <stdlib.h>
#include "common_module.h"
#include "chf_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define EVENTS          (4096)                                                      // A power of 2
#define BEHIND_MS       (36)                                                        // More than a frame and a block
#define MOST_MS         (120)                                                       // Any more, and miss some out
#define LEVEL           (14000.0f)
#define HALF_LIFE       (0.009f)                                                    // Seconds
#define STEPS           (32)                                                        // Of 8 lines, before it all repeats

typedef struct { uint32_t time;uint8_t what,data; } EVENT;

static EVENT *events;
static uint32_t in = 0,out = 0;
static uint32_t machineTime = 0;                                                    // How far the machine has got
static uint32_t playTime = 0;                                                       // How far the sound has
static float playPart = 0.0f;                                                       // and part of a clock
static int rate = 48000;
static volatile bool isOn = true;
static int tone = 0;                                                                // 0-3, and how loud it is, 0-1
static float loudness = 0.0f;
static uint32_t position = 0;                                                       // Clocks into the repeat of all of the tones

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

void AUDSetOn(int on) { isOn = on != 0; }
int AUDGetOn(void) { return isOn; }

bool AUDInitialise(int sampleRate) {
    #ifdef RUNTIME
    events = malloc(sizeof(EVENT) * EVENTS);
    #else
    events = heap_caps_malloc(sizeof(EVENT) * EVENTS,MALLOC_CAP_SPIRAM);
    #endif
    rate = sampleRate;
    return events != NULL;
}

void KEEPINRAM(AUDWrite)(int what,uint8_t data,int64_t now) {
    if (events == NULL || in - GET(out) >= EVENTS) return;                          // (Full : it is running flat out.)
    events[in % EVENTS] = (EVENT){ (uint32_t)now,what,data };
    SET(in,in + 1);
}

void KEEPINRAM(AUDAdvance)(int64_t now) { SET(machineTime,(uint32_t)now); }

static void _Do(const EVENT *e) {
    tone = (e->what == SOUND_TONE) ? e->data : 0;
    loudness = (tone != 0) ? 1.0f : 0.0f;
}

/**
 * @brief      Some clocks of it : its level, added up.
 */
static float KEEPINRAM(_Run)(uint32_t clocks) {
    static const uint8_t masks[4] = { 0,1,2,0x14 };                                 // The steps in which each is on have all of these bits.
    const uint32_t step = MCHThis()->tone;
    const uint8_t mask = masks[tone];
    uint32_t on = 0;
    const float was = loudness;
    loudness -= loudness * clocks * (0.6931f / HALF_LIFE) / MCHThis()->clock;
    for (uint32_t left = clocks;left > 0;) {
        const uint32_t room = step - position % step,n = (left < room) ? left : room;
        if (mask != 0 && (position / step & mask) == mask) on += n;
        position += n;left -= n;
        if (position >= step * STEPS) position = 0;
    }
    return on * was * LEVEL;
}

static float KEEPINRAM(_Sample)(uint32_t until) {
    float sum = 0.0f;
    const uint32_t from = playTime;
    while (out != GET(in)) {
        const EVENT *e = &events[out % EVENTS];
        if ((int32_t)(e->time - until) > 0) break;
        if ((int32_t)(e->time - playTime) > 0) { sum += _Run(e->time - playTime);playTime = e->time; }
        _Do(e);
        SET(out,out + 1);
    }
    if (until != playTime) sum += _Run(until - playTime);
    playTime = until;
    return (until == from) ? 0.0f : sum / (until - from);
}

void AUDFill(int16_t *stereo,int frames) {
    static float average = 0.0f;
    const int clock = MCHThis()->clock;
    const uint32_t now = GET(machineTime);
    const float usual = (float)clock * BEHIND_MS / 1000;
    int32_t behind = (int32_t)(now - playTime);
    if (behind > clock / 1000 * MOST_MS || behind < 0 || average == 0.0f) {     // Faster than real, or restarted
        playTime = now - (uint32_t)usual;
        while (out != GET(in) && (int32_t)(events[out % EVENTS].time - playTime) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
        behind = usual;average = usual;
    }
    average += ((float)behind - average) * 0.02f;
    float change = (average - usual) * (0.015f / (usual / 2));
    change = (change > 0.015f) ? 0.015f : (change < -0.015f) ? -0.015f : change;
    const float step = (float)clock / rate * (1.0f + change);
    for (;frames > 0;frames--) {
        playPart += step;
        const uint32_t clocks = playPart;
        playPart -= clocks;
        const bool isRunning = (int32_t)(now - playTime) > (int32_t)clocks;         // (Stopped, or slower than real : the same goes on.)
        const float y = isRunning ? _Sample(playTime + clocks) : _Run(clocks) / clocks;
        const int16_t v = isOn ? y : 0;
        *stereo++ = v;*stereo++ = v;
    }
}
