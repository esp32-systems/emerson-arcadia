// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_module.h
//      Purpose :   Signetics 2650 CPU emulation, interface.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The CPU is compiled into the application's machine : include cpu_execute.h in one C file, with the macros that say how
//      it gets at everything outside it.
//

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "common_module.h"

#define CPU_RETURNS         (8)                                                     // Return addresses, in the CPU

//
//      The CPU's state. It can be read or changed between calls to CPUExecute(), not during one.
//
typedef struct _CPU2650State {
    uint8_t r[7];                                                                   // R0, R1-R3, and the other R1-R3
    uint8_t psu,psl;                                                                // The status, upper and lower
    uint16_t pc;                                                                    // 15 bits
    uint16_t returns[CPU_RETURNS];
    bool isHalted;
    int32_t breakAddress[2];                                                        // Debugger : the breakpoint, step over (-1 none)
    bool breakHit;                                                                  // and a stop at one
    uint64_t totalCycles;                                                           // Clocks run since the reset
} CPU2650STATE;

extern CPU2650STATE cpu2650;

#define CPU_PSU_SP          (0x07)                                                  // The last return address
#define CPU_PSU_INHIBIT     (0x20)
#define CPU_PSU_FLAG        (0x40)                                                  // An output
#define CPU_PSU_SENSE       (0x80)                                                  // and an input
#define CPU_PSL_C           (0x01)                                                  // Carry, or not borrow
#define CPU_PSL_COM         (0x02)                                                  // Compare without signs
#define CPU_PSL_OVF         (0x04)
#define CPU_PSL_WC          (0x08)                                                  // Arithmetic and rotates use the carry
#define CPU_PSL_RS          (0x10)                                                  // The other R1-R3
#define CPU_PSL_IDC         (0x20)                                                  // Carry out of bit 3
#define CPU_PSL_CC          (0xC0)                                                  // 0 zero or equal, 1 more, 2 less
enum { CPU_CONTROL,CPU_DATA,CPU_EXTENDED };                                         // Where REDC, REDD and REDE read

#define CPU_REGISTER(n)     (cpu2650.r[((n) != 0 && (cpu2650.psl & CPU_PSL_RS)) ? (n) + 3 : (n)])

//
//      Disassembly (src/cpu_disassemble.c) : read8 reads memory.
//
int CPUDisassemble(uint16_t address,uint8_t (*read8)(uint16_t),char *buffer);       // Returns the length in bytes

//
//      These are in cpu_execute.h, which one C file of the application includes after defining how memory is read and written.
//
void CPUReset(void);
int CPUExecute(int cycles);                                                         // Run for at least so many clocks : returns those run
int CPUCyclesNow(void);                                                             // In CPUExecute() : clocks so far
