// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disassembler.c
//      Purpose :   F8 debugger : disassembly, and where step over stops.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "cpu_module.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

/**
 * @brief      A byte of memory, as the CPU sees it, with no I/O side effects.
 */
static uint8_t _Peek(uint16_t address) {
    return dbgPeek(address);
}

/**
 * @brief      Disassemble one instruction.
 *
 * @param[in]  address  Where it is
 * @param      buffer   The text
 *
 * @return     The instruction's length
 */
int DBGDisassemble(uint16_t address,char *buffer) {
    return CPUDisassemble(address,_Peek,buffer);
}

/**
 * @brief      Where step over stops : after a call (pi, or pk, which goes to the address in K).
 *
 * @param[in]  address  The instruction
 *
 * @return     The address after it, or -1 if it is not one of those
 */
int32_t DBGStepOverAddress(uint16_t address) {
    const uint8_t op = _Peek(address);
    return (op == 0x28) ? (uint16_t)(address + 3) : (op == 0x0C) ? (uint16_t)(address + 1) : -1;
}
