// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_disassemble.c
//      Purpose :   Signetics 2650 disassembler.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The names are Signetics's, in lower case. * is indirect, and ,r1+ an index that goes up first.
//

#include <stdio.h>
#include "cpu_module.h"

static const char *const names[64] = {                                              // For each four. ? is in singles[], or isn't an instruction
    "lodz","lodi","lodr","loda","?","retc","bctr","bcta","eorz","eori","eorr","eora","redc","rete","bstr","bsta",
    "andz","andi","andr","anda","rrr","rede","brnr","brna","iorz","iori","iorr","iora","redd","?","bsnr","bsna",
    "addz","addi","addr","adda","?","dar","bcfr","bcfa","subz","subi","subr","suba","wrtc","?","bsfr","bsfa",
    "strz","?","strr","stra","rrl","wrte","birr","bira","comz","comi","comr","coma","wrtd","tmi","bdrr","bdra"
};
static const struct { uint8_t op,length;const char *name; } singles[] = {
    { 0x12,1,"spsu" },{ 0x13,1,"spsl" },{ 0x40,1,"halt" },{ 0x74,2,"cpsu" },{ 0x75,2,"cpsl" },{ 0x76,2,"ppsu" },{ 0x77,2,"ppsl" },
    { 0x92,1,"lpsu" },{ 0x93,1,"lpsl" },{ 0xB4,2,"tpsu" },{ 0xB5,2,"tpsl" },{ 0xC0,1,"nop" },
    { 0x9B,2,"zbrr" },{ 0x9F,3,"bxa" },{ 0xBB,2,"zbsr" },{ 0xBF,3,"bsxa" }
};
static const char *const conditions[4] = { "eq","gt","lt","un" };

static uint16_t _Near(uint16_t from,uint8_t b) { return (from & 0x6000) | ((from + ((b & 0x7F) ^ 0x40) - 0x40) & 0x1FFF); }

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
    const uint8_t op = read8(address),b = read8(address + 1),c = read8(address + 2);
    const int n = op & 3,form = (op >> 2) & 3;
    const char *star = (b & 0x80) ? "*" : "";
    for (unsigned i = 0;i < sizeof(singles) / sizeof(singles[0]);i++) if (singles[i].op == op) {
        const int length = singles[i].length;
        if (op == 0x9B || op == 0xBB) sprintf(buffer,"%s %s$%04X",singles[i].name,star,_Near(0,b));
        else if (length == 3) sprintf(buffer,"%s %s$%04X,r3",singles[i].name,star,(b << 8 | c) & 0x7FFF);
        else if (length == 2) sprintf(buffer,"%s $%02X",singles[i].name,b);
        else sprintf(buffer,"%s",singles[i].name);
        return length;
    }
    const char *name = names[op >> 2];
    if (name[0] == '?') { sprintf(buffer,"?? $%02X",op);return 1; }
    if (op & 0x10) {                                                                // Branches, and those with only a register
        const bool isCondition = form != 0 && (op & 0x40) == 0 && op >> 2 != 0x25;
        char with[4];
        if (isCondition) sprintf(with,"%s",conditions[n]); else sprintf(with,"r%d",n);
        if (form == 2) { sprintf(buffer,"%s,%s %s$%04X",name,with,star,_Near(address + 2,b));return 2; }
        if (form == 3) { sprintf(buffer,"%s,%s %s$%04X",name,with,star,(b << 8 | c) & 0x7FFF);return 3; }
        if (op >> 2 == 0x15 || op >> 2 == 0x35 || op >> 2 == 0x3D) { sprintf(buffer,"%s,%s $%02X",name,with,b);return 2; }
        sprintf(buffer,"%s,%s",name,with);
        return 1;
    }
    if (form == 0) { sprintf(buffer,"%s r%d",name,n);return 1; }
    if (op >> 2 == 0x0C || op >> 2 == 0x1C || op >> 2 == 0x2C || op >> 2 == 0x3C) { sprintf(buffer,"%s,r%d",name,n);return 1; }
    if (form == 1) { sprintf(buffer,"%s,r%d $%02X",name,n,b);return 2; }
    if (form == 2) { sprintf(buffer,"%s,r%d %s$%04X",name,n,star,_Near(address + 2,b));return 2; }
    static const char *const how[4] = { "","+","-","" };
    char index[8] = "";
    if (b & 0x60) sprintf(index,",r%d%s",n,how[(b >> 5) & 3]);
    sprintf(buffer,"%s,r%d %s$%04X%s",name,(b & 0x60) ? 0 : n,star,(address & 0x6000) | ((b << 8 | c) & 0x1FFF),index);
    return 3;
}
