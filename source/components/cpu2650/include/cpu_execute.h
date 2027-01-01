// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_execute.h
//      Purpose :   Signetics 2650 CPU emulation core.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      This is the emulator itself. It is included by ONE C file of the application, after defining how memory and
//      ports are read and written, so that they are compiled inline :
//
//          #define CPU_READ8(address)          ...     (gives uint8_t, address is 15 bits)
//          #define CPU_WRITE8(address,data)    ...
//          #define CPU_IN(space,port)          ...     (CPU_CONTROL, CPU_DATA, or CPU_EXTENDED and its 8 bits)
//          #define CPU_OUT(space,port,data)    ...
//          #define CPU_SENSE()                 ...     (the pin, gives bool)
//          #include "cpu_execute.h"
//
//      Time is in clocks, of which there are 3 in each machine cycle. An instruction's time passes before it does anything.
//
//      Memory is in 8K pages. The PC and every address but a branch's go round in theirs. Most instructions have four forms : with a
//      register (Z), a byte (I), an address near the PC (R), or any in the page (A). R and A can be indirect, and A indexed.
//
//      There are no interrupts, as nothing here has one.
//
//      With CPU_DEBUGGER defined CPUExecute() goes through the debugger (debugger/cpu_debugger.h), and the run loop is
//      CPUExecuteInstructions(), which stops before an instruction at a break address.
//

#pragma once

#include "cpu_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#if !defined(CPU_READ8) || !defined(CPU_WRITE8) || !defined(CPU_IN) || !defined(CPU_OUT) || !defined(CPU_SENSE)
#error "Define the macros at the top before including cpu_execute.h"
#endif

#define PAGE                (0x6000)
#define IN_PAGE             (0x1FFF)
#define ALL                 (0x7FFF)
#define INDIRECT            (0x80)                                                  // In the first byte of an address
#define INDIRECT_TIME       (6)
#define RETURN_TIME         (6)                                                     // More, if it does return
#define PSU_UNUSED          (0x18)

static int _cpuCycles;                                                              // Clocks run in this CPUExecute()

int CPUCyclesNow(void) { return _cpuCycles; }

static const uint8_t _times[64] = {                                                 // Clocks, for each four
    6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9,
    6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9,6,6,9,12,6,9,9,9
};

// *******************************************************************************************
//
//                                        Addresses
//
// *******************************************************************************************

static inline uint16_t _InPage(uint16_t page,uint16_t address) { return (page & PAGE) | (address & IN_PAGE); }

static inline uint8_t _Fetch(void) {
    const uint8_t b = CPU_READ8(cpu2650.pc);
    cpu2650.pc = _InPage(cpu2650.pc,cpu2650.pc + 1);
    return b;
}

static inline uint16_t _Indirect(uint16_t address) {
    _cpuCycles += INDIRECT_TIME;
    const uint8_t high = CPU_READ8(address);
    return (high << 8 | CPU_READ8(_InPage(address,address + 1))) & ALL;
}

/**
 * @brief      An address 64 below to 63 above the next instruction.
 */
static inline uint16_t _Relative(void) {
    const uint8_t b = _Fetch();
    const uint16_t a = _InPage(cpu2650.pc,cpu2650.pc + ((b & 0x7F) ^ 0x40) - 0x40);
    return (b & INDIRECT) ? _Indirect(a) : a;
}

/**
 * @brief      The same, from address 0. ZBRR and ZBSR have it.
 */
static inline uint16_t _NearZero(void) {
    const uint8_t b = _Fetch();
    const uint16_t a = (((b & 0x7F) ^ 0x40) - 0x40) & IN_PAGE;
    return (b & INDIRECT) ? _Indirect(a) : a;
}

/**
 * @brief      Any address, for a branch.
 */
static inline uint16_t _Anywhere(void) {
    const uint8_t high = _Fetch();
    const uint16_t a = (high << 8 | _Fetch()) & ALL;
    return (high & INDIRECT) ? _Indirect(a) : a;
}

/**
 * @brief      One in the page, which can be indexed. If it is, the register is the index, and R0 is the one that is used.
 *
 * @param      n  The register : changed to 0 if it is indexed
 */
static inline uint16_t _Absolute(int *n) {
    const uint16_t page = cpu2650.pc;
    const uint8_t high = _Fetch();
    uint16_t a = _InPage(page,high << 8 | _Fetch());
    if (high & INDIRECT) a = _Indirect(a);
    const int how = high & 0x60;
    if (how == 0) return a;
    if (how == 0x20) CPU_REGISTER(*n)++; else if (how == 0x40) CPU_REGISTER(*n)--;
    a = _InPage(a,a + CPU_REGISTER(*n));
    *n = 0;
    return a;
}

/**
 * @brief      Where the operand of one of the four forms is. (Not for Z and I.)
 */
static inline uint16_t _Address(uint8_t op,int *n) { return (op & 4) ? _Absolute(n) : _Relative(); }

// *******************************************************************************************
//
//                                        Arithmetic
//
// *******************************************************************************************

static inline void _Condition(uint8_t result) {
    cpu2650.psl = (cpu2650.psl & ~CPU_PSL_CC) | ((result == 0) ? 0 : (result & 0x80) ? 0x80 : 0x40);
}

static inline void _Set(int n,uint8_t data) { CPU_REGISTER(n) = data;_Condition(data); }

/**
 * @brief      Add, or subtract, which is adding the opposite. The carry and IDC are 1 for no borrow.
 */
static inline void _Add(int n,uint8_t data,bool isSubtract) {
    const uint8_t a = CPU_REGISTER(n),b = isSubtract ? ~data : data;
    const int carry = (cpu2650.psl & CPU_PSL_WC) ? cpu2650.psl & CPU_PSL_C : isSubtract;
    const int sum = a + b + carry;
    cpu2650.psl &= ~(CPU_PSL_C | CPU_PSL_OVF | CPU_PSL_IDC);
    if (sum > 0xFF) cpu2650.psl |= CPU_PSL_C;
    if ((a & 15) + (b & 15) + carry > 15) cpu2650.psl |= CPU_PSL_IDC;
    if (~(a ^ b) & (a ^ sum) & 0x80) cpu2650.psl |= CPU_PSL_OVF;
    _Set(n,sum);
}

static inline void _Compare(uint8_t a,uint8_t b) {
    const int difference = (cpu2650.psl & CPU_PSL_COM) ? a - b : (int8_t)a - (int8_t)b;
    cpu2650.psl = (cpu2650.psl & ~CPU_PSL_CC) | ((difference == 0) ? 0 : (difference < 0) ? 0x80 : 0x40);
}

/**
 * @brief      RRL and RRR. With WC it goes through the carry, and IDC is bit 5 of the result.
 */
static inline void _Rotate(int n,bool isLeft) {
    const uint8_t was = CPU_REGISTER(n);
    const bool isWithCarry = (cpu2650.psl & CPU_PSL_WC) != 0;
    const uint8_t out = isLeft ? was >> 7 : was & 1,in = isWithCarry ? cpu2650.psl & CPU_PSL_C : out;
    const uint8_t now = isLeft ? was << 1 | in : was >> 1 | in << 7;
    if (isWithCarry) cpu2650.psl = (cpu2650.psl & ~(CPU_PSL_C | CPU_PSL_IDC)) | out | (now & CPU_PSL_IDC);
    cpu2650.psl = (cpu2650.psl & ~CPU_PSL_OVF) | (((was ^ now) & 0x80) ? CPU_PSL_OVF : 0);
    _Set(n,now);
}

/**
 * @brief      DAR : put a digit right after adding or subtracting. Neither half carries into the other.
 */
static inline void _DecimalAdjust(int n) {
    uint8_t a = CPU_REGISTER(n);
    if (!(cpu2650.psl & CPU_PSL_C)) a += 0xA0;
    if (!(cpu2650.psl & CPU_PSL_IDC)) a = (a & 0xF0) | ((a + 0x0A) & 0x0F);
    CPU_REGISTER(n) = a;
}

// *******************************************************************************************
//
//                                   Status, and branches
//
// *******************************************************************************************

static inline uint8_t _Upper(void) { return (cpu2650.psu & ~(CPU_PSU_SENSE | PSU_UNUSED)) | (CPU_SENSE() ? CPU_PSU_SENSE : 0); }

/**
 * @brief      TPSU, TPSL and TMI : are all of these bits 1 ?
 */
static inline void _Test(uint8_t data,uint8_t bits) {
    cpu2650.psl = (cpu2650.psl & ~CPU_PSL_CC) | (((data & bits) == bits) ? 0 : 0x80);
}

/**
 * @brief      A branch, or a call, if it is to be. Otherwise its address is missed out.
 */
static inline void _Branch(bool isTaken,bool isAbsolute,bool isCall) {
    if (!isTaken) { cpu2650.pc = _InPage(cpu2650.pc,cpu2650.pc + (isAbsolute ? 2 : 1));return; }
    const uint16_t to = isAbsolute ? _Anywhere() : _Relative();
    if (isCall) {
        cpu2650.psu = (cpu2650.psu & ~CPU_PSU_SP) | ((cpu2650.psu + 1) & CPU_PSU_SP);
        cpu2650.returns[cpu2650.psu & CPU_PSU_SP] = cpu2650.pc;
    }
    cpu2650.pc = to;
}

/**
 * @brief      The four that branch with an opcode of their own : near address 0, or any address with R3 added.
 */
static inline void _BranchOther(bool isIndexed,bool isCall) {
    const uint16_t to = isIndexed ? (_Anywhere() + CPU_REGISTER(3)) & ALL : _NearZero();
    if (isCall) {
        cpu2650.psu = (cpu2650.psu & ~CPU_PSU_SP) | ((cpu2650.psu + 1) & CPU_PSU_SP);
        cpu2650.returns[cpu2650.psu & CPU_PSU_SP] = cpu2650.pc;
    }
    cpu2650.pc = to;
}

static inline void _Return(bool isTaken,bool isEnable) {
    if (!isTaken) return;
    _cpuCycles += RETURN_TIME;
    cpu2650.pc = cpu2650.returns[cpu2650.psu & CPU_PSU_SP];
    cpu2650.psu = (cpu2650.psu & ~CPU_PSU_SP) | ((cpu2650.psu - 1) & CPU_PSU_SP);
    if (isEnable) cpu2650.psu &= ~CPU_PSU_INHIBIT;
}

static inline bool _Is(int condition) { return condition == 3 || cpu2650.psl >> 6 == condition; }

// *******************************************************************************************
//
//                                     The instructions
//
// *******************************************************************************************

/**
 * @brief      Those which aren't in fours : the status, and a few others.
 */
static inline void _ExecuteSingle(uint8_t op) {
    switch (op) {
        case 0x12: _Set(0,_Upper());break;                                          // SPSU
        case 0x13: _Set(0,cpu2650.psl);break;                                       // SPSL
        case 0x74: cpu2650.psu &= ~_Fetch();break;                                  // CPSU
        case 0x75: cpu2650.psl &= ~_Fetch();break;                                  // CPSL
        case 0x76: cpu2650.psu |= _Fetch() & ~(CPU_PSU_SENSE | PSU_UNUSED);break;   // PPSU
        case 0x77: cpu2650.psl |= _Fetch();break;                                   // PPSL
        case 0x92: cpu2650.psu = cpu2650.r[0] & ~(CPU_PSU_SENSE | PSU_UNUSED);break; // LPSU
        case 0x93: cpu2650.psl = cpu2650.r[0];break;                                // LPSL
        case 0xB4: _Test(_Upper(),_Fetch());break;                                  // TPSU
        case 0xB5: _Test(cpu2650.psl,_Fetch());break;                               // TPSL
    }
}

/**
 * @brief      Do one, whose first byte has been fetched and its time taken.
 */
static inline void _CPUExecuteOpcode(uint8_t op) {
    int n = op & 3;                                                                 // The register, or the condition
    switch (op >> 2) {
        // -------------------------------------------------------------------
        //      The eight that have four forms.
        // -------------------------------------------------------------------
        case 0x00: _Set(0,CPU_REGISTER(n));break;                                   // LODZ
        case 0x01: _Set(n,_Fetch());break;                                          // LODI
        case 0x02: case 0x03: { const uint16_t a = _Address(op,&n);_Set(n,CPU_READ8(a));break; }
        case 0x08: _Set(0,cpu2650.r[0] ^ CPU_REGISTER(n));break;                    // EORZ
        case 0x09: _Set(n,CPU_REGISTER(n) ^ _Fetch());break;
        case 0x0A: case 0x0B: { const uint16_t a = _Address(op,&n);_Set(n,CPU_REGISTER(n) ^ CPU_READ8(a));break; }
        case 0x10:                                                                  // ANDZ, but with R0 it is HALT
            if (n != 0) { _Set(0,cpu2650.r[0] & CPU_REGISTER(n));break; }
            cpu2650.isHalted = true;cpu2650.pc = _InPage(cpu2650.pc,cpu2650.pc - 1);
            break;
        case 0x11: _Set(n,CPU_REGISTER(n) & _Fetch());break;
        case 0x12: case 0x13: { const uint16_t a = _Address(op,&n);_Set(n,CPU_REGISTER(n) & CPU_READ8(a));break; }
        case 0x18: _Set(0,cpu2650.r[0] | CPU_REGISTER(n));break;                    // IORZ
        case 0x19: _Set(n,CPU_REGISTER(n) | _Fetch());break;
        case 0x1A: case 0x1B: { const uint16_t a = _Address(op,&n);_Set(n,CPU_REGISTER(n) | CPU_READ8(a));break; }
        case 0x20: _Add(0,CPU_REGISTER(n),false);break;                             // ADDZ
        case 0x21: _Add(n,_Fetch(),false);break;
        case 0x22: case 0x23: { const uint16_t a = _Address(op,&n);_Add(n,CPU_READ8(a),false);break; }
        case 0x28: _Add(0,CPU_REGISTER(n),true);break;                              // SUBZ
        case 0x29: _Add(n,_Fetch(),true);break;
        case 0x2A: case 0x2B: { const uint16_t a = _Address(op,&n);_Add(n,CPU_READ8(a),true);break; }
        case 0x30: if (n != 0) _Set(n,cpu2650.r[0]);break;                          // STRZ, and with R0 it is NOP
        case 0x32: case 0x33: { const uint16_t a = _Address(op,&n);CPU_WRITE8(a,CPU_REGISTER(n));break; }
        case 0x38: _Compare(cpu2650.r[0],CPU_REGISTER(n));break;                    // COMZ
        case 0x39: _Compare(CPU_REGISTER(n),_Fetch());break;
        case 0x3A: case 0x3B: { const uint16_t a = _Address(op,&n);_Compare(CPU_REGISTER(n),CPU_READ8(a));break; }

        // -------------------------------------------------------------------
        //      Others with a register.
        // -------------------------------------------------------------------
        case 0x14: _Rotate(n,false);break;                                          // RRR
        case 0x34: _Rotate(n,true);break;                                           // RRL
        case 0x25: _DecimalAdjust(n);break;                                         // DAR
        case 0x3D: _Test(CPU_REGISTER(n),_Fetch());break;                           // TMI
        case 0x0C: _Set(n,CPU_IN(CPU_CONTROL,0));break;                             // REDC
        case 0x1C: _Set(n,CPU_IN(CPU_DATA,0));break;                                // REDD
        case 0x15: { const uint8_t port = _Fetch();(void)port;_Set(n,CPU_IN(CPU_EXTENDED,port));break; }
        case 0x2C: CPU_OUT(CPU_CONTROL,0,CPU_REGISTER(n));break;                    // WRTC
        case 0x3C: CPU_OUT(CPU_DATA,0,CPU_REGISTER(n));break;                       // WRTD
        case 0x35: { const uint8_t port = _Fetch();(void)port;CPU_OUT(CPU_EXTENDED,port,CPU_REGISTER(n));break; }

        // -------------------------------------------------------------------
        //      Branches. Bit 2 is the long form, and the B, S of a name a call.
        // -------------------------------------------------------------------
        case 0x05: _Return(_Is(n),false);break;                                     // RETC
        case 0x0D: _Return(_Is(n),true);break;                                      // RETE
        case 0x06: case 0x07: case 0x0E: case 0x0F:                                 // BCTR, BCTA, BSTR, BSTA
            _Branch(_Is(n),op & 4,op & 0x20);break;
        case 0x26: case 0x27: case 0x2E: case 0x2F:                                 // BCFR, BCFA, BSFR, BSFA
            if (n == 3) _BranchOther(op & 4,op & 0x20);                             // ZBRR, BXA, ZBSR, BSXA
            else _Branch(!_Is(n),op & 4,op & 0x20);
            break;
        case 0x16: case 0x17: case 0x1E: case 0x1F:                                 // BRNR, BRNA, BSNR, BSNA
            _Branch(CPU_REGISTER(n) != 0,op & 4,op & 0x20);break;
        case 0x36: case 0x37: _Branch(++CPU_REGISTER(n) != 0,op & 4,false);break;   // BIRR, BIRA
        case 0x3E: case 0x3F: _Branch(--CPU_REGISTER(n) != 0,op & 4,false);break;   // BDRR, BDRA
        default: _ExecuteSingle(op);break;
    }
}

/**
 * @brief      Its time, in clocks. Nearly all in a four take the same.
 */
static inline int _Time(uint8_t op) { return (op == 0x92 || op == 0x93) ? 6 : _times[op >> 2]; }

/**
 * @brief      Reset. The registers are left as they were, but the real ones could have anything in them.
 */
void CPUReset(void) {
    cpu2650.pc = 0;cpu2650.psu = cpu2650.psl = 0;
    cpu2650.isHalted = cpu2650.breakHit = false;
    cpu2650.totalCycles = 0;
}

/**
 * @brief      The run loop.
 */
#ifdef CPU_DEBUGGER
int CPUExecuteInstructions(int cycles) {
#else
int CPUExecute(int cycles) {
#endif
    _cpuCycles = 0;
    while (_cpuCycles < cycles) {
        #ifdef CPU_DEBUGGER
        if (cpu2650.pc == cpu2650.breakAddress[0] || cpu2650.pc == cpu2650.breakAddress[1]) { cpu2650.breakHit = true;break; }
        #endif
        const uint8_t op = _Fetch();
        _cpuCycles += _Time(op);
        _CPUExecuteOpcode(op);
    }
    cpu2650.totalCycles += _cpuCycles;
    return _cpuCycles;
}

#ifdef CPU_DEBUGGER
int CPUExecute(int cycles) { return DBGExecute(cycles); }
#endif
