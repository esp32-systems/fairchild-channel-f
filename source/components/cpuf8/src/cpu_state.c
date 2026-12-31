// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_state.c
//      Purpose :   Fairchild F8 CPU emulation : its state.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "cpu_module.h"

CPUF8STATE cpuf8 = { .breakAddress = { -1,-1 } };

/**
 * @brief      Set the interrupt request line. It stays as it is until changed.
 *
 * @param      asserted  true if a device is interrupting
 */
void CPUSetINT(bool asserted) { cpuf8.intLine = asserted; }
