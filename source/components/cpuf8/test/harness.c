// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      harness.c
//      Purpose :   Tests the F8 core : results, flags and times that can be worked out from its manual.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      There is no published test program for an F8. So arithmetic is compared, for every pair of bytes, with what it should be
//      worked out another way, each instruction's time with the manual's, and the rest is a few small programs. Exits 1 if any is wrong.
//

#include <stdio.h>
#include <string.h>
#include "cpu_module.h"

static uint8_t memory[0x10000],ports[256];
#define CPU_READ8(a)            (memory[(uint16_t)(a)])
#define CPU_WRITE8(a,d)         memory[(uint16_t)(a)] = (d)
#define CPU_IN(p)               (ports[p])
#define CPU_OUT(p,d)            ports[p] = (d)
#define CPU_INTERRUPT_VECTOR()  (CPUSetINT(false),0x1234)
#include "cpu_execute.h"

static int failures = 0,checks = 0;

static void _Check(bool ok,const char *what,int value) {
    checks++;
    if (!ok && failures++ < 20) printf("Wrong : %s (%X)\n",what,value);
}

/**
 * @brief      Put a program at $0000 and run some of its instructions.
 *
 * @return     The clocks they took
 */
static int _Run(const uint8_t *code,int size,int instructions) {
    int clocks = 0;
    memcpy(memory,code,size);
    cpuf8.pc0 = 0;cpuf8.isPrivileged = false;
    while (instructions-- > 0) clocks += CPUExecute(1);
    return clocks;
}
#define RUN(n,...)  _Run((const uint8_t[]){ __VA_ARGS__ },sizeof((const uint8_t[]){ __VA_ARGS__ }),n)

static int _Flags(int v) { return ((v & 0xFF) == 0 ? CPU_W_Z : 0) | ((v & 0x80) ? 0 : CPU_W_S); }

static void _Arithmetic(void) {
    for (int a = 0;a < 256;a++) for (int b = 0;b < 256;b++) {
        const int sum = a + b,signedSum = (int8_t)a + (int8_t)b;
        cpuf8.w = CPU_W_I;cpuf8.a = a;cpuf8.r[3] = b;
        RUN(1,0xC3);                                                                // as 3
        _Check(cpuf8.a == (sum & 0xFF) && cpuf8.w == (CPU_W_I | _Flags(sum) | (sum > 255 ? CPU_W_C : 0) |
               (signedSum > 127 || signedSum < -128 ? CPU_W_O : 0)),"as",a << 8 | b);
        const int difference = b - a,signedDifference = (int8_t)b - (int8_t)a;
        cpuf8.w = 0;cpuf8.a = a;
        RUN(1,0x25,b);                                                              // ci : the byte - A
        _Check(cpuf8.a == a && cpuf8.w == (_Flags(difference) | (b >= a ? CPU_W_C : 0) |
               (signedDifference > 127 || signedDifference < -128 ? CPU_W_O : 0)),"ci",a << 8 | b);
        if ((a & 15) > 9 || a > 0x99 || (b & 15) > 9 || b > 0x99) continue;
        const int decimal = (a >> 4) * 10 + (a & 15) + (b >> 4) * 10 + (b & 15),shown = decimal % 100;
        cpuf8.w = 0;cpuf8.a = a;cpuf8.r[3] = b;
        RUN(2,0x24,0x66,0xD3);                                                      // ai $66 : asd 3
        _Check(cpuf8.a == ((shown / 10) << 4 | shown % 10) && ((cpuf8.w & CPU_W_C) != 0) == (decimal > 99),"asd",a << 8 | b);
    }
}

//
//      Each instruction's time, in halves of a short cycle, from the F8 manual's table. A branch isn't taken, but for br. 0 : not one
//
static const uint8_t halves[256] = {
    2,2,2,2,2,2,2,2,8,8,2,2,8,8,8,8, 8,8,2,2,2,2,5,5,2,2,4,4,4,4,2,2,
    5,5,5,5,5,5,8,8,13,11,12,2,4,0,0,0, 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,0,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    6,6,6,6,6,6,6,6,5,5,5,5,5,5,5,4, 7,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
    4,4,0,0,8,8,8,8,8,8,8,8,8,8,8,8, 4,4,0,0,8,8,8,8,8,8,8,8,8,8,8,8,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0, 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0
};

static void _Times(void) {
    for (int op = 0;op < 256;op++) {
        if (halves[op] == 0) continue;
        cpuf8.w = (op >= 0x90) ? 0x0F : 0;cpuf8.isar = 7;cpuf8.dc0 = 0x4000;        // No branch is taken
        if (op == 0x90) cpuf8.w = 0;
        _Check(RUN(1,op,0,0) == halves[op] * 2,"time of",op);
    }
    cpuf8.w = 0x0F;_Check(RUN(1,0x84,4) == 14 && cpuf8.pc0 == 5,"bz taken",cpuf8.pc0);
    cpuf8.isar = 3;_Check(RUN(1,0x8F,0xFF) == 10 && cpuf8.pc0 == 0,"br7 taken",cpuf8.pc0);
}

static void _Programs(void) {
    cpuf8.w = 0;cpuf8.pc1 = 0;
    RUN(1,0x28,0x20,0x10);                                                          // pi $2010
    _Check(cpuf8.pc0 == 0x2010 && cpuf8.pc1 == 3 && cpuf8.a == 0x20,"pi",cpuf8.pc1);
    memory[0x2010] = 0x1C;CPUExecute(1);                                            // pop
    _Check(cpuf8.pc0 == 3,"pop",cpuf8.pc0);
    RUN(6,0x62,0x6F,0x70,0x5D,0x7F,0x5E);                                           // lisu 2 : lisl 7 : lis 0 : lr i,a : lis 15 : lr d,a
    _Check(cpuf8.isar == 027 && cpuf8.r[027] == 0 && cpuf8.r[020] == 15,"isar goes round",cpuf8.isar);
    RUN(5,0x2A,0x30,0x00,0x20,0x5A,0x17,0x2C,0x2C);                                 // dci $3000 : li $5A : st : xdc : xdc
    _Check(memory[0x3000] == 0x5A && cpuf8.dc0 == 0x3001,"st",cpuf8.dc0);
    cpuf8.w = 0;CPUSetINT(true);
    RUN(2,0x1B,0x2B,0x2B);                                                          // ei : nop. It isn't taken after ei
    _Check(cpuf8.pc0 == 2,"interrupt after ei",cpuf8.pc0);
    memory[0x1234] = 0x2B;
    _Check(CPUExecute(1) == 28 && cpuf8.pc0 == 0x1235 && cpuf8.pc1 == 2 && !(cpuf8.w & CPU_W_I),"interrupt",cpuf8.pc0);
}

static uint8_t _Read(uint16_t a) { return memory[a]; }

static void _Disassembly(void) {
    char buffer[32];
    for (int op = 0;op < 256;op++) {
        memory[0] = op;memory[1] = memory[2] = 0;
        const int length = CPUDisassemble(0,_Read,buffer);
        if (halves[op] == 0) { _Check(buffer[0] == '?' && length == 1,"not an instruction",op);continue; }
        cpuf8.w = (op >= 0x91) ? 0x0F : 0;cpuf8.isar = 7;
        RUN(1,op,0,0);
        if ((op & 0xF0) != 0x90 && op != 0x0C && op != 0x0D && op != 0x1C && op != 0x28 && op != 0x29) _Check(cpuf8.pc0 == length,buffer,op);
    }
}

int main(void) {
    CPUReset();
    _Arithmetic();_Times();_Programs();_Disassembly();
    printf("%d checks, %d wrong\n",checks,failures);
    return failures != 0;
}
