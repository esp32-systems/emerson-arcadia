// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      harness.c
//      Purpose :   Tests the 2650 core : results, flags and times that can be worked out from its manual.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Arithmetic is compared, for every pair of bytes, with what it should be worked out another way, each instruction's time and
//      length with a table, and the rest is small programs. Exits 1 if any is wrong.
//

#include <stdio.h>
#include <string.h>
#include "cpu_module.h"

static uint8_t memory[0x8000],wrote[3],device;
static bool sense;
#define CPU_READ8(a)            (memory[a])
#define CPU_WRITE8(a,d)         memory[a] = (d)
#define CPU_IN(s,p)             (0x50 + (s) + (p))
#define CPU_OUT(s,p,d)          { wrote[s] = (d);device = (p); }
#define CPU_SENSE()             (sense)
#include "cpu_execute.h"

#define START       (0x0100)
#define C           CPU_PSL_C
#define WC          CPU_PSL_WC
#define OVF         CPU_PSL_OVF
#define IDC         CPU_PSL_IDC

static int failures = 0,checks = 0;

static void _Check(bool ok,const char *what,int value) {
    checks++;
    if (!ok && failures++ < 20) printf("Wrong : %s (%X)\n",what,value);
}

/**
 * @brief      Put a program somewhere and run some of its instructions.
 *
 * @return     The clocks they took
 */
static int _Run(uint16_t at,const uint8_t *code,int size,int instructions) {
    int cycles = 0;
    memcpy(memory + at,code,size);
    cpu2650.pc = at;
    while (instructions-- > 0) cycles += CPUExecute(1);
    return cycles;
}
#define RUN(n,...)  _Run(START,(const uint8_t[]){ __VA_ARGS__ },sizeof((const uint8_t[]){ __VA_ARGS__ }),n)
#define CC          (cpu2650.psl >> 6)

static int _Sign(int n) { return (n == 0) ? 0 : (n > 0) ? 1 : 2; }

static void _Arithmetic(void) {
    for (int a = 0;a < 256;a++) for (int b = 0;b < 256;b++) for (int carry = 0;carry < 2;carry++) {
        const int sum = a + b + carry,whole = (int8_t)a + (int8_t)b + carry,half = (a & 15) + (b & 15) + carry;
        cpu2650.psl = WC | carry;cpu2650.r[0] = a;cpu2650.r[2] = b;
        RUN(1,0x82);                                                                // addz r2
        _Check(cpu2650.r[0] == (sum & 255) && (cpu2650.psl & 0x3F) == (WC | (sum > 255 ? C : 0) | (half > 15 ? IDC : 0) |
               ((whole < -128 || whole > 127) ? OVF : 0)) && CC == _Sign((int8_t)sum),"addz",a << 8 | b);
        const int less = a - b - 1 + carry,wholeLess = (int8_t)a - (int8_t)b - 1 + carry,halfLess = (a & 15) - (b & 15) - 1 + carry;
        cpu2650.psl = WC | carry;cpu2650.r[3] = a;
        RUN(1,0xA7,b);                                                              // subi,r3
        _Check(cpu2650.r[3] == (less & 255) && (cpu2650.psl & 0x3F) == (WC | (less >= 0 ? C : 0) | (halfLess >= 0 ? IDC : 0) |
               ((wholeLess < -128 || wholeLess > 127) ? OVF : 0)) && CC == _Sign((int8_t)less),"subi",a << 8 | b);
        cpu2650.psl = carry;cpu2650.r[1] = a;                                       // Without WC
        RUN(1,0x85,b);_Check(cpu2650.r[1] == ((a + b) & 255),"addi, no carry",a << 8 | b);
        cpu2650.psl = carry;cpu2650.r[1] = a;
        RUN(1,0xA5,b);_Check(cpu2650.r[1] == ((a - b) & 255) && (cpu2650.psl & C) == (a >= b),"subi, no borrow",a << 8 | b);
        cpu2650.psl = carry ? CPU_PSL_COM : 0;cpu2650.r[1] = a;
        RUN(1,0xE5,b);_Check(CC == _Sign(carry ? a - b : (int8_t)a - (int8_t)b),"comi",a << 8 | b);
        if ((a & 15) > 9 || a > 0x99 || (b & 15) > 9 || b > 0x99) continue;
        const int tens = (a >> 4) * 10 + (a & 15),other = (b >> 4) * 10 + (b & 15),shown = (tens + other + carry) % 100;
        cpu2650.psl = WC | carry;cpu2650.r[1] = a;
        cpu2650.r[1] = a + 0x66; // As programs do : add 66, add, dar
        RUN(2,0x85,b,0x95);
        _Check(cpu2650.r[1] == (shown / 10 << 4 | shown % 10) && (cpu2650.psl & C) == (tens + other + carry > 99),
               "dar, adding",a << 8 | b);
        const int left = (tens - other - 1 + carry + 100) % 100;
        cpu2650.psl = WC | carry;cpu2650.r[1] = a;
        RUN(2,0xA5,b,0x95);
        _Check(cpu2650.r[1] == (left / 10 << 4 | left % 10),"dar, subtracting",a << 8 | b);
    }
    for (int a = 0;a < 256;a++) for (int carry = 0;carry < 2;carry++) {
        const int left = a << 1 | carry,right = a >> 1 | carry << 7;
        cpu2650.psl = WC | carry;cpu2650.r[1] = a;RUN(1,0xD1);
        _Check(cpu2650.r[1] == (left & 255) && (cpu2650.psl & C) == a >> 7 && (cpu2650.psl & IDC) == (left & IDC),"rrl, wc",a);
        cpu2650.psl = WC | carry;cpu2650.r[1] = a;RUN(1,0x51);
        _Check(cpu2650.r[1] == right && (cpu2650.psl & C) == (a & 1) && (cpu2650.psl & IDC) == (right & IDC),"rrr, wc",a);
        cpu2650.psl = carry;cpu2650.r[1] = a;RUN(1,0xD1);
        _Check(cpu2650.r[1] == ((a << 1 | a >> 7) & 255) && (cpu2650.psl & C) == carry && CC == _Sign((int8_t)cpu2650.r[1]),"rrl",a);
        cpu2650.psl = carry;cpu2650.r[1] = a;RUN(1,0x51);
        _Check(cpu2650.r[1] == ((a >> 1 | a << 7) & 255) && (cpu2650.psl & C) == carry,"rrr",a);
        cpu2650.r[3] = a;cpu2650.r[0] = 0x3C;RUN(1,0x23);_Check(cpu2650.r[0] == (a ^ 0x3C),"eorz",a);
        cpu2650.r[0] = 0x3C;RUN(1,0x43);_Check(cpu2650.r[0] == (a & 0x3C),"andz",a);
        cpu2650.r[0] = 0x3C;RUN(1,0x63);_Check(cpu2650.r[0] == (a | 0x3C),"iorz",a);
        RUN(1,0xF7,0x3C);_Check(CC == (((a & 0x3C) == 0x3C) ? 0 : 2),"tmi",a);
    }
}

//
//      Each instruction's machine cycles, and bytes. 0 : not one. A branch isn't done here, and a return is.
//
static const char *const times[16] = {
    "2222222233334444","0022555533333333","2222222233334444","2222555533333333",
    "2222222233334444","2222333333333333","2222222233334444","2222333333333333",
    "2222222233334444","0022333333333333","2222222233334444","2222330033333333",
    "2222000033334444","2222333333333333","2222222233334444","2222333333333333"
};
static const char *const lengths[16] = {
    "1111222222223333","0011111122223333","1111222222223333","1111111122223333",
    "1111222222223333","1111222222223333","1111222222223333","1111222222223333",
    "1111222222223333","0011111122223333","1111222222223333","1111220022223333",
    "1111000022223333","1111222222223333","1111222222223333","1111222222223333"
};

static uint8_t _Read(uint16_t a) { return memory[a & 0x7FFF]; }

static void _Times(void) {
    char buffer[32];
    for (int op = 0;op < 256;op++) {
        const int time = times[op >> 4][op & 15] - '0',bytes = lengths[op >> 4][op & 15] - '0';
        memory[START] = op;memory[START + 1] = memory[START + 2] = 0;
        const int length = CPUDisassemble(START,_Read,buffer);
        if (time == 0) { _Check(buffer[0] == '?' && length == 1,"not an instruction",op);continue; }
        _Check(length == bytes,buffer,length);
        const bool isBranch = (op & 0x18) == 0x18,isReturn = (op & 0xDC) == 0x14,isIncrement = op >= 0xD8;
        memset(cpu2650.r,isIncrement ? ((op & 0x20) ? 1 : 0xFF) : 0,7);
        cpu2650.psl = ((op & 3) == 0) ? 0x40 : 0;                                   // So that BCT isn't taken, and RETC is when it is BCT's opposite
        if (isReturn) cpu2650.psl = (op & 3) << 6;
        if (isBranch && (op & 0x80) && !isIncrement) cpu2650.psl = (op & 3) << 6;   // BCF
        cpu2650.returns[0] = 0x0200;cpu2650.psu = 0;cpu2650.isHalted = false;
        cpu2650.pc = START;
        _Check(CPUExecute(1) == time * 3,buffer,op);
        if (!isReturn && op != 0x40 && !(isBranch && (op & 3) == 3)) _Check(cpu2650.pc == START + bytes,buffer,cpu2650.pc);
    }
}

static void _Addresses(void) {
    CPUReset();memset(cpu2650.r,0,7);
    memory[0x0140] = 0x11;memory[0x00C2] = 0x22;memory[0x0120] = 0x12;memory[0x0121] = 0x34;memory[0x1234] = 0x33;
    RUN(1,0x09,0x3E);_Check(cpu2650.r[1] == 0x11,"lodr forwards",cpu2650.r[1]);
    RUN(1,0x09,0x40);_Check(cpu2650.r[1] == 0x22,"lodr back",cpu2650.r[1]);
    _Check(RUN(1,0x09,0x9E) == 15 && cpu2650.r[1] == 0x33,"lodr indirect",cpu2650.r[1]);
    _Check(RUN(1,0x0D,0x81,0x20) == 18 && cpu2650.r[1] == 0x33,"loda indirect",cpu2650.r[1]);
    cpu2650.r[2] = 3;memory[0x1237] = 0x44;memory[0x1238] = 0x55;memory[0x1236] = 0x66;
    RUN(1,0x0E,0xE1,0x20);_Check(cpu2650.r[0] == 0x44 && cpu2650.r[2] == 3,"loda indirect, indexed",cpu2650.r[0]);
    RUN(1,0x0E,0x32,0x34);_Check(cpu2650.r[0] == 0x55 && cpu2650.r[2] == 4,"loda ,r2+",cpu2650.r[0]);
    cpu2650.r[2] = 3;RUN(1,0x0E,0x52,0x34);_Check(cpu2650.r[0] == 0x66 && cpu2650.r[2] == 2,"loda ,r2-",cpu2650.r[0]);
    cpu2650.r[0] = 0x99;cpu2650.r[3] = 0x10;RUN(1,0xCF,0x72,0x34);_Check(memory[0x1244] == 0x99,"stra indexed",memory[0x1244]);
    cpu2650.r[3] = 0x77;RUN(1,0xCF,0x1F,0xFE);_Check(memory[0x1FFE] == 0x77,"stra",memory[0x1FFE]);
    const uint8_t load[] = { 0x0D,0x12,0x34 };
    memory[0x3234] = 0xAB;_Run(0x2100,load,3,1);_Check(cpu2650.r[1] == 0xAB,"loda is in this page",cpu2650.r[1]);
    memory[0x2000] = 0x5A;_Run(0x3FFE,(const uint8_t[]){ 0x05 },1,0);memory[0x3FFF] = 0x05;cpu2650.pc = 0x3FFF;CPUExecute(1);
    _Check(cpu2650.r[1] == 0x5A && cpu2650.pc == 0x2001,"the PC goes round in its page",cpu2650.pc);
}

static void _Branches(void) {
    CPUReset();
    RUN(1,0x1F,0x52,0x34);_Check(cpu2650.pc == 0x5234,"bcta,un",cpu2650.pc);
    memory[0x0120] = 0x12;memory[0x0121] = 0x34;
    _Check(RUN(1,0x1F,0x81,0x20) == 15 && cpu2650.pc == 0x1234,"bcta indirect",cpu2650.pc);
    RUN(1,0x1B,0x7E);_Check(cpu2650.pc == START,"bctr to itself",cpu2650.pc);
    RUN(1,0x3F,0x42,0x00);_Check(cpu2650.pc == 0x4200 && cpu2650.psu == 1 && cpu2650.returns[1] == START + 3,"bsta",cpu2650.pc);
    memory[0x4200] = 0x17;CPUExecute(1);_Check(cpu2650.pc == START + 3 && cpu2650.psu == 0,"retc,un",cpu2650.pc);
    for (int i = 0;i < 9;i++) RUN(1,0x3F,0x42,0x00);
    _Check((cpu2650.psu & 7) == 1,"eight returns",cpu2650.psu);
    RUN(1,0x9B,0x7F);_Check(cpu2650.pc == 0x1FFF,"zbrr back from 0",cpu2650.pc);
    RUN(1,0xBB,0x10);_Check(cpu2650.pc == 0x0010 && (cpu2650.psu & 7) == 2,"zbsr",cpu2650.pc);
    cpu2650.r[3] = 0x21;RUN(1,0x9F,0x12,0x00);_Check(cpu2650.pc == 0x1221,"bxa",cpu2650.pc);
    RUN(1,0xBF,0x7F,0xFF);_Check(cpu2650.pc == 0x0020 && (cpu2650.psu & 7) == 3,"bsxa",cpu2650.pc);
    for (int n = 0;n < 3;n++) for (int is = 0;is < 3;is++) {
        cpu2650.psl = is << 6;RUN(1,0x18 | n,0x10);_Check((cpu2650.pc == START + 0x12) == (n == is),"bctr",n);
        cpu2650.psl = is << 6;RUN(1,0x98 | n,0x10);_Check((cpu2650.pc == START + 0x12) == (n != is),"bcfr",n);
    }
    cpu2650.r[1] = 2;RUN(1,0xF9,0x10);_Check(cpu2650.pc == START + 0x12 && cpu2650.r[1] == 1,"bdrr",cpu2650.r[1]);
    RUN(1,0xF9,0x10);_Check(cpu2650.pc == START + 2 && cpu2650.r[1] == 0,"bdrr to 0",cpu2650.r[1]);
    cpu2650.r[1] = 0xFF;RUN(1,0xDD,0x12,0x34);_Check(cpu2650.pc == START + 3 && cpu2650.r[1] == 0,"bira to 0",cpu2650.r[1]);
    RUN(1,0x5D,0x12,0x34);_Check(cpu2650.pc == START + 3,"brna, and it is 0",cpu2650.pc);
    cpu2650.r[1] = 7;RUN(1,0x79,0x10);_Check(cpu2650.pc == START + 0x12,"bsnr",cpu2650.pc);
}

static void _Status(void) {
    CPUReset();memset(cpu2650.r,0,7);
    RUN(4,0x05,0x11,0x77,0x10,0x05,0x22,0x75,0x10);                                 // lodi,r1 : ppsl rs : lodi,r1 : cpsl rs
    _Check(cpu2650.r[1] == 0x11 && cpu2650.r[4] == 0x22,"the other registers",cpu2650.r[4]);
    sense = true;RUN(1,0x12);_Check(cpu2650.r[0] == 0x80 && CC == 2,"spsu, and sense",cpu2650.r[0]);
    RUN(1,0xB4,0x80);_Check(CC == 0,"tpsu",CC);sense = false;RUN(1,0xB4,0x80);_Check(CC == 2,"tpsu, no sense",CC);
    RUN(1,0x76,0xFF);_Check(cpu2650.psu == 0x67,"ppsu",cpu2650.psu);
    RUN(1,0x74,0x47);_Check(cpu2650.psu == 0x20,"cpsu",cpu2650.psu);
    RUN(3,0x04,0xFF,0x93,0x13);_Check(cpu2650.r[0] == 0xFF && cpu2650.psl == (0xBF),"lpsl, spsl",cpu2650.psl);
    RUN(2,0x04,0xFF,0x92);_Check(cpu2650.psu == 0x67,"lpsu",cpu2650.psu);
    CPUReset();
    cpu2650.returns[0] = 0x0300;cpu2650.psu = 0x20;RUN(1,0x37);_Check(cpu2650.pc == 0x0300 && cpu2650.psu == 7,"rete",cpu2650.psu);
    RUN(1,0x31);_Check(cpu2650.r[1] == 0x50,"redc",cpu2650.r[1]);RUN(1,0x71);_Check(cpu2650.r[1] == 0x51,"redd",cpu2650.r[1]);
    RUN(1,0x55,0x08);_Check(cpu2650.r[1] == 0x5A,"rede",cpu2650.r[1]);
    RUN(1,0xD5,0x44);_Check(wrote[CPU_EXTENDED] == 0x5A && device == 0x44,"wrte",device);
    RUN(1,0xB1);_Check(wrote[CPU_CONTROL] == 0x5A,"wrtc",wrote[0]);RUN(1,0xF1);_Check(wrote[CPU_DATA] == 0x5A,"wrtd",wrote[1]);
    RUN(3,0x40);_Check(cpu2650.pc == START && cpu2650.isHalted,"halt",cpu2650.pc);
}

static void _Names(void) {
    static const struct { uint8_t code[3];const char *is; } is[] = {
        { { 0x01 },"lodz r1" },{ { 0x06,0x12 },"lodi,r2 $12" },{ { 0x0B,0xFE },"lodr,r3 *$0100" },{ { 0x0D,0x92,0x34 },"loda,r1 *$1234" },
        { { 0xCE,0x38,0x00 },"stra,r0 $1800,r2+" },{ { 0xCE,0x78,0x00 },"stra,r0 $1800,r2" },{ { 0x1B,0x7E },"bctr,un $0100" },
        { { 0x3F,0x42,0x00 },"bsta,un $4200" },{ { 0x15 },"retc,gt" },{ { 0x94 },"dar,r0" },{ { 0xF6,0x08 },"tmi,r2 $08" },
        { { 0x9B,0x7F },"zbrr $1FFF" },
        { { 0x9F,0x12,0x00 },"bxa $1200,r3" },{ { 0xC0 },"nop" },{ { 0x59,0x00 },"brnr,r1 $0102" },
        { { 0x30 },"redc,r0" },{ { 0x56,0x01 },"rede,r2 $01" }
    };
    char buffer[32];
    for (unsigned i = 0;i < sizeof(is) / sizeof(is[0]);i++) {
        memcpy(memory + START,is[i].code,3);CPUDisassemble(START,_Read,buffer);
        _Check(strcmp(buffer,is[i].is) == 0,buffer,i);
    }
}

int main(void) {
    CPUReset();
    _Arithmetic();_Times();_Addresses();_Branches();_Status();_Names();
    printf("%d checks, %d wrong\n",checks,failures);
    return failures != 0;
}
