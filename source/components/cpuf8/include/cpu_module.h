// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_module.h
//      Purpose :   Fairchild F8 CPU emulation, interface.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "common_module.h"

//
//      The CPU's state. It can be read or changed between calls to CPUExecute(), not during one. PC0, PC1, DC0 and DC1 are
//      really in each of the memory chips, which all keep the same.
//
typedef struct _CPUF8State {
    uint8_t a,w,isar;                                                               // W is the flags
    uint8_t r[64];                                                                  // The scratchpad : 9 is J, 10-11 H, 12-13 K, 14-15 Q
    uint16_t pc0,pc1,dc0,dc1;                                                       // PC0 is the next instruction, PC1 the return address
    bool intLine;                                                                   // Interrupt request (CPUSetINT)
    bool isPrivileged;                                                              // The last was one that no interrupt can follow.
    int32_t breakAddress[2];                                                        // Debugger : the breakpoint, step over (-1 none)
    bool breakHit;                                                                  // and a stop at one
    uint64_t totalCycles;                                                           // Clocks run since the reset
} CPUF8STATE;

extern CPUF8STATE cpuf8;

#define CPU_W_S             (0x01)                                                  // The flags : positive (it is 1 for that),
#define CPU_W_C             (0x02)                                                  // carry, zero, overflow,
#define CPU_W_Z             (0x04)
#define CPU_W_O             (0x08)
#define CPU_W_I             (0x10)                                                  // and interrupts allowed

void CPUSetINT(bool asserted);                                                      // The request line : taken when it can be

//
//      Disassembly (src/cpu_disassemble.c) : read8 reads memory.
//
int CPUDisassemble(uint16_t address,uint8_t (*read8)(uint16_t),char *buffer);       // Returns the length in bytes

//
//      These are in cpu_execute.h, which one C file of the application includes after defining how memory is read and written.
//
void CPUReset(void);                                                                // PC0 is 0, and interrupts off
int CPUExecute(int cycles);                                                         // Run for at least so many clocks : returns those run
int CPUCyclesNow(void);                                                             // In CPUExecute() : clocks so far
