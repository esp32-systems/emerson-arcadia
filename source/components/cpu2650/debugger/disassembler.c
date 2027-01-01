// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disassembler.c
//      Purpose :   2650 debugger : disassembly, and where step over stops.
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
 * @brief      Where step over stops : after a call (call).
 *
 * @param[in]  address  The instruction
 *
 * @return     The address after it, or -1 if it is not one of those
 */
int32_t DBGStepOverAddress(uint16_t address) {
    const uint8_t op = _Peek(address);
    if ((op & 0x38) != 0x38 || op >= 0xC0) return -1;
    return (address & 0x6000) | ((address + ((op & 4) ? 3 : 2)) & 0x1FFF);
}
