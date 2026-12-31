// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_disassemble.c
//      Purpose :   Fairchild F8 disassembler.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The names are those of Fairchild's manual, in lower case. A register is its number in decimal, or s (through ISAR), i
//      (then ISAR goes up) or d (down). Branches show where they go.
//

#include <stdio.h>
#include "cpu_module.h"

static const char *const low[0x30] = {                                              // $ is a byte, % two
    "lr a,ku","lr a,kl","lr a,qu","lr a,ql","lr ku,a","lr kl,a","lr qu,a","lr ql,a","lr k,p","lr p,k","lr a,is","lr is,a",
    "pk","lr p0,q","lr q,dc","lr dc,q","lr dc,h","lr h,dc","sr 1","sl 1","sr 4","sl 4","lm","st","com","lnk","di","ei",
    "pop","lr w,j","lr j,w","inc","li $","ni $","oi $","xi $","ai $","ci $","in $","out $","pi %","jmp %","dci %","nop","xdc"
};
static const char *const eight[8] = { "am","amd","nm","om","xm","cm","adc","br7" };
static const char *const whenTrue[8] = { "bt 0,","bp ","bc ","bt 3,","bz ","bt 5,","bt 6,","bt 7," };
static const char *const whenFalse[16] = { "br ","bm ","bnc ","bf 3,","bnz ","bf 5,","bf 6,","bf 7,","bno ","bf 9,","bf 10,",
                                           "bf 11,","bf 12,","bf 13,","bf 14,","bf 15," };
static const char *const registers[16] = { "0","1","2","3","4","5","6","7","8","9","10","11","s","i","d",NULL };

/**
 * @brief      Disassemble an instruction.
 *
 * @param[in]  address  Where it is
 * @param      read8    Reads memory
 * @param      buffer   The text, 24 characters at most
 *
 * @return     Its length
 */
int CPUDisassemble(uint16_t address,uint8_t (*read8)(uint16_t),char *buffer) {
    const uint8_t op = read8(address),next = read8(address + 1);
    const int n = op & 15;
    const uint16_t to = address + 1 + (int8_t)next;
    const char *name = NULL;
    switch (op >> 4) {
        case 0: case 1: case 2:
            if (low[op] == NULL) break;
            for (const char *p = low[op];*p != '\0';p++) {
                if (*p == '$') { sprintf(buffer,"$%02X",next);return 2; }
                if (*p == '%') { sprintf(buffer,"$%02X%02X",next,read8(address + 2));return 3; }
                *buffer++ = *p;*buffer = '\0';
            }
            return 1;
        case 3: name = "ds %s";break;
        case 4: name = "lr a,%s";break;
        case 5: name = "lr %s,a";break;
        case 6: sprintf(buffer,"%s %d",(n < 8) ? "lisu" : "lisl",n & 7);return 1;
        case 7: sprintf(buffer,"lis %d",n);return 1;
        case 8:
            if (n < 8) { sprintf(buffer,"%s$%04X",whenTrue[n],to);return 2; }
            if (n < 15) { sprintf(buffer,"%s",eight[n - 8]);return 1; }
            sprintf(buffer,"br7 $%04X",to);return 2;
        case 9: sprintf(buffer,"%s$%04X",whenFalse[n],to);return 2;
        case 10: case 11:
            if (n == 2 || n == 3) break;
            sprintf(buffer,"%s %d",(op < 0xB0) ? "ins" : "outs",n);return 1;
        case 12: name = "as %s";break;
        case 13: name = "asd %s";break;
        case 14: name = "xs %s";break;
        case 15: name = "ns %s";break;
    }
    if (name != NULL && registers[n] != NULL) sprintf(buffer,name,registers[n]); else sprintf(buffer,"?? $%02X",op);
    return 1;
}
