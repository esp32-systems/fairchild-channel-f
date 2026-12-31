// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_execute.h
//      Purpose :   Fairchild F8 CPU emulation core.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      This is the emulator itself. It is included by ONE C file of the application, after defining how memory and
//      ports are read and written, so that they are compiled inline :
//
//          #define CPU_READ8(address)          ...     (gives uint8_t ; address is uint16_t)
//          #define CPU_WRITE8(address,data)    ...
//          #define CPU_IN(port)                ...
//          #define CPU_OUT(port,data)          ...
//          #define CPU_INTERRUPT_VECTOR()      ...     (the interrupting device's, which then stops asking)
//          #include "cpu_execute.h"
//
//      CPU_FETCH8(address) reads instructions, and is CPU_READ8 if it isn't given. Where the memory makes the CPU wait, a
//      macro calls CPUWait(clocks). CPUEndSoon() ends CPUExecute() after this instruction, if a device will now do
//      something sooner than it was going to.
//
//      Time is in the clock's own cycles (2MHz at most). The F8 does things in short cycles of 4 clocks and long ones of 6, and
//      its manual gives an instruction's time in short ones : 1 is 4 here, and 2.5 is 10.
//
//      The real one fetches an instruction as the one before finishes, before it looks for an interrupt. Here it is fetched as it
//      begins, which takes the same time. W's S flag is 1 for a positive number. No interrupt is taken after EI, PI, PK, POP,
//      JMP, OUT, OUTS 4-15 or LR W,J.
//
//      With CPU_DEBUGGER defined CPUExecute() goes through the debugger (debugger/cpu_debugger.h), and the run loop is
//      CPUExecuteInstructions(), which stops before an instruction at a break address.
//

#pragma once

#include "cpu_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#if !defined(CPU_READ8) || !defined(CPU_WRITE8) || !defined(CPU_IN) || !defined(CPU_OUT) || !defined(CPU_INTERRUPT_VECTOR)
#error "Define the macros at the top before including cpu_execute.h"
#endif
#ifndef CPU_FETCH8
#define CPU_FETCH8(a)       CPU_READ8(a)
#endif

#define SHORT_CYCLE         (4)
#define LONG_CYCLE          (6)

static int _cpuCycles;                                                              // Clocks run in this CPUExecute()
static int _cpuLimit;                                                               // It ends when it gets to this

int CPUCyclesNow(void) { return _cpuCycles; }
static inline void CPUWait(int clocks) { _cpuCycles += clocks; }
static inline void CPUEndSoon(void) { _cpuLimit = _cpuCycles; }                     // After this instruction

#define SHORT()             _cpuCycles += SHORT_CYCLE
#define LONG()              _cpuCycles += LONG_CYCLE

#define _RA                 cpuf8.a
#define _RW                 cpuf8.w
#define _REG(n)             cpuf8.r[n]
#define _PAIR(n)            ((uint16_t)((cpuf8.r[n] << 8) | cpuf8.r[(n) + 1]))

// *******************************************************************************************
//
//                                    Memory and arithmetic
//
// *******************************************************************************************

static inline uint8_t _Immediate(void) {
    const uint8_t d = CPU_FETCH8(cpuf8.pc0);
    cpuf8.pc0++;
    return d;
}

static inline uint8_t _ReadDC(void) {
    const uint8_t d = CPU_READ8(cpuf8.dc0);
    cpuf8.dc0++;LONG();
    return d;
}

static inline void _SetPair(int n,uint16_t v) { cpuf8.r[n] = v >> 8;cpuf8.r[n + 1] = v & 0xFF; }

/**
 * @brief      The flags for a result : O and C are 0.
 */
static inline uint8_t _Logic(uint8_t v) {
    _RW = (_RW & CPU_W_I) | (v == 0 ? CPU_W_Z : 0) | ((v & 0x80) ? 0 : CPU_W_S);
    return v;
}

static inline uint8_t _Add(uint8_t a,uint8_t b,int carry) {
    const int r = a + b + carry;
    _Logic(r & 0xFF);
    _RW |= ((r >> 8) ? CPU_W_C : 0) | (((a ^ r) & (b ^ r) & 0x80) ? CPU_W_O : 0);
    return r;
}

/**
 * @brief      Decimal addition : the program has added $66 to one of them first. The flags are those of adding them in binary, and
 *             then each digit that had no carry has the 6 taken off again.
 */
static inline uint8_t _AddDecimal(uint8_t a,uint8_t b) {
    const uint8_t sum = _Add(a,b,0);
    uint8_t low = sum & 0x0F,high = sum & 0xF0;
    if ((a & 0x0F) + (b & 0x0F) <= 0x0F) low = (low + 0x0A) & 0x0F;
    if (!(_RW & CPU_W_C)) high += 0xA0;
    return high | low;
}

/**
 * @brief      The register that the low 4 bits of an instruction choose : 0-11, or through ISAR, whose low 3 bits may then go up or
 *             down by 1.
 */
static inline int _Which(int n) {
    if (n < 12) return n;
    const int is = cpuf8.isar;
    if (n == 13) cpuf8.isar = (is & 0x38) | ((is + 1) & 7);
    if (n == 14) cpuf8.isar = (is & 0x38) | ((is - 1) & 7);
    return is;
}

static inline void _Branch(bool taken) {
    if (!taken) { _Immediate();SHORT();return; }
    cpuf8.pc0 += (int8_t)CPU_FETCH8(cpuf8.pc0);                                     // From its own address, not the next instruction's
    LONG();
}

// *******************************************************************************************
//
//                                      Instructions
//
// *******************************************************************************************

#define SIXTEEN(n)          case (n) ... (n) + 15
#define REGISTERS_OF(n)     case (n) ... (n) + 14                                   // (15 isn't an instruction)

static inline void _CPUExecuteOpcode(uint8_t op) {
    uint8_t v;
    uint16_t w;
    cpuf8.isPrivileged = false;
    SHORT();
    switch (op) {
        case 0x00: case 0x01: case 0x02: case 0x03: _RA = _REG(12 + op);break;      // lr a,ku kl qu ql
        case 0x04: case 0x05: case 0x06: case 0x07: _REG(8 + op) = _RA;break;       // lr ku,a ...
        case 0x08: _SetPair(12,cpuf8.pc1);LONG();LONG();break;                      // lr k,p
        case 0x09: cpuf8.pc1 = _PAIR(12);LONG();LONG();break;                       // lr p,k
        case 0x0A: _RA = cpuf8.isar;break;                                          // lr a,is
        case 0x0B: cpuf8.isar = _RA & 0x3F;break;                                   // lr is,a
        case 0x0C: cpuf8.pc1 = cpuf8.pc0;cpuf8.pc0 = _PAIR(12);LONG();LONG();cpuf8.isPrivileged = true;break; // pk
        case 0x0D: cpuf8.pc0 = _PAIR(14);LONG();LONG();break;                       // lr p0,q
        case 0x0E: _SetPair(14,cpuf8.dc0);LONG();LONG();break;                      // lr q,dc
        case 0x0F: cpuf8.dc0 = _PAIR(14);LONG();LONG();break;                       // lr dc,q
        case 0x10: cpuf8.dc0 = _PAIR(10);LONG();LONG();break;                       // lr dc,h
        case 0x11: _SetPair(10,cpuf8.dc0);LONG();LONG();break;                      // lr h,dc
        case 0x12: _RA = _Logic(_RA >> 1);break;                                    // sr 1
        case 0x13: _RA = _Logic(_RA << 1);break;                                    // sl 1
        case 0x14: _RA = _Logic(_RA >> 4);break;                                    // sr 4
        case 0x15: _RA = _Logic(_RA << 4);break;                                    // sl 4
        case 0x16: _RA = _ReadDC();break;                                           // lm
        case 0x17: CPU_WRITE8(cpuf8.dc0,_RA);cpuf8.dc0++;LONG();break;              // st
        case 0x18: _RA = _Logic(~_RA);break;                                        // com
        case 0x19: _RA = _Add(_RA,0,(_RW & CPU_W_C) ? 1 : 0);break;                 // lnk
        case 0x1A: SHORT();_RW &= ~CPU_W_I;break;                                   // di
        case 0x1B: SHORT();_RW |= CPU_W_I;cpuf8.isPrivileged = true;break;          // ei
        case 0x1C: SHORT();cpuf8.pc0 = cpuf8.pc1;cpuf8.isPrivileged = true;break;   // pop
        case 0x1D: SHORT();_RW = _REG(9) & 0x1F;cpuf8.isPrivileged = true;break;    // lr w,j
        case 0x1E: _REG(9) = _RW;break;                                             // lr j,w
        case 0x1F: _RA = _Add(_RA,1,0);break;                                       // inc

        case 0x20: _RA = _Immediate();LONG();break;                                 // li
        case 0x21: _RA = _Logic(_RA & _Immediate());LONG();break;                   // ni
        case 0x22: _RA = _Logic(_RA | _Immediate());LONG();break;                   // oi
        case 0x23: _RA = _Logic(_RA ^ _Immediate());LONG();break;                   // xi
        case 0x24: _RA = _Add(_RA,_Immediate(),0);LONG();break;                     // ai
        case 0x25: _Add(~_RA,_Immediate(),1);LONG();break;                          // ci : the byte - A
        case 0x26: v = _Immediate();LONG();LONG();_RA = _Logic(CPU_IN(v));break;    // in
        case 0x27: v = _Immediate();LONG();LONG();CPU_OUT(v,_RA);cpuf8.isPrivileged = true;break; // out
        case 0x28: case 0x29:                                                       // pi, jmp : A is lost
            _RA = _Immediate();LONG();
            if (op == 0x28) { cpuf8.pc1 = cpuf8.pc0 + 1;SHORT(); }
            cpuf8.pc0 = CPU_FETCH8(cpuf8.pc0) | (_RA << 8);LONG();LONG();
            cpuf8.isPrivileged = true;break;
        case 0x2A: w = _Immediate() << 8;LONG();SHORT();w |= _Immediate();LONG();SHORT();cpuf8.dc0 = w;break; // dci
        case 0x2C: SHORT();w = cpuf8.dc0;cpuf8.dc0 = cpuf8.dc1;cpuf8.dc1 = w;break; // xdc

        REGISTERS_OF(0x30): v = _Which(op & 15);_REG(v) = _Add(_REG(v),0xFF,0);_cpuCycles += LONG_CYCLE - SHORT_CYCLE;break; // ds
        REGISTERS_OF(0x40): _RA = _REG(_Which(op & 15));break;                      // lr a,r
        REGISTERS_OF(0x50): _REG(_Which(op & 15)) = _RA;break;                      // lr r,a
        case 0x60 ... 0x67: cpuf8.isar = (cpuf8.isar & 0x07) | ((op & 7) << 3);break; // lisu
        case 0x68 ... 0x6F: cpuf8.isar = (cpuf8.isar & 0x38) | (op & 7);break;      // lisl
        SIXTEEN(0x70): _RA = op & 15;break;                                         // lis
        case 0x80 ... 0x87: SHORT();_Branch((_RW & op & 7) != 0);break;             // bt
        case 0x88: _RA = _Add(_RA,_ReadDC(),0);break;                               // am
        case 0x89: _RA = _AddDecimal(_RA,_ReadDC());break;                          // amd
        case 0x8A: _RA = _Logic(_RA & _ReadDC());break;                             // nm
        case 0x8B: _RA = _Logic(_RA | _ReadDC());break;                             // om
        case 0x8C: _RA = _Logic(_RA ^ _ReadDC());break;                             // xm
        case 0x8D: _Add(~_RA,_ReadDC(),1);break;                                    // cm : the byte - A
        case 0x8E: cpuf8.dc0 += (int8_t)_RA;LONG();break;                           // adc
        case 0x8F: _Branch((cpuf8.isar & 7) != 7);break;                            // br7
        SIXTEEN(0x90): SHORT();_Branch((_RW & op & 15) == 0);break;                 // bf (90 is br)
        case 0xA0: case 0xA1: SHORT();_RA = _Logic(CPU_IN(op & 15));break;          // ins 0, 1 : the CPU's own
        case 0xA4 ... 0xAF: LONG();LONG();_RA = _Logic(CPU_IN(op & 15));break;      // ins
        case 0xB0: case 0xB1: SHORT();CPU_OUT(op & 15,_RA);break;                   // outs 0, 1
        case 0xB4 ... 0xBF: LONG();LONG();CPU_OUT(op & 15,_RA);cpuf8.isPrivileged = true;break; // outs
        REGISTERS_OF(0xC0): _RA = _Add(_RA,_REG(_Which(op & 15)),0);break;          // as
        REGISTERS_OF(0xD0): SHORT();_RA = _AddDecimal(_RA,_REG(_Which(op & 15)));break; // asd
        REGISTERS_OF(0xE0): _RA = _Logic(_RA ^ _REG(_Which(op & 15)));break;        // xs
        REGISTERS_OF(0xF0): _RA = _Logic(_RA & _REG(_Which(op & 15)));break;        // ns
        default: break;                                                             // nop, and those that aren't instructions
    }
}

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      Reset : PC1 has where it was, and only the interrupt flag of W changes.
 */
void CPUReset(void) {
    cpuf8.pc1 = cpuf8.pc0;cpuf8.pc0 = 0;
    cpuf8.w &= ~CPU_W_I;cpuf8.isPrivileged = false;
    cpuf8.totalCycles = 0;
}

/**
 * @brief      Run instructions.
 *
 * @param      cycles  At least this many clocks
 *
 * @return     Those run (a few more, to the end of an instruction) : fewer after CPUEndSoon(), or at a break address
 */
#ifdef CPU_DEBUGGER
int KEEPINRAM(CPUExecuteInstructions)(int cycles) {
#else
int KEEPINRAM(CPUExecute)(int cycles) {
#endif
    _cpuCycles = 0;_cpuLimit = cycles;
    while (_cpuCycles < _cpuLimit) {
        if (cpuf8.intLine && (cpuf8.w & CPU_W_I) && !cpuf8.isPrivileged) {
            LONG();LONG();LONG();LONG();
            cpuf8.pc1 = cpuf8.pc0;cpuf8.pc0 = CPU_INTERRUPT_VECTOR();
            cpuf8.w &= ~CPU_W_I;
        }
        #ifdef CPU_DEBUGGER
        if ((int32_t)cpuf8.pc0 == cpuf8.breakAddress[0] || (int32_t)cpuf8.pc0 == cpuf8.breakAddress[1]) {
            cpuf8.breakHit = true;                                                  // A break address : stop before it.
            break;
        }
        #endif
        _CPUExecuteOpcode(_Immediate());
    }
    cpuf8.totalCycles += _cpuCycles;
    return _cpuCycles;
}

#ifdef CPU_DEBUGGER
/**
 * @brief      CPUExecute(), through the debugger.
 */
int CPUExecute(int cycles) { return DBGExecute(cycles); }
#endif
