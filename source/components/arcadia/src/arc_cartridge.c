// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arc_cartridge.c
//      Purpose :   Emerson Arcadia 2001 : cartridges.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Files are copies of the ROM. The first 4K is at 0000, the next at 2000, and a third at 3000. Under 4K it is there more than once,
//      and there is FF where there is nothing.
//
//      Golf isn't like the others : its second part, 2K, is at 4000. Nothing in the file says so, but its own branches go there, so those
//      are counted.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "arc_module.h"

#define SMALLEST        (0x0100)
#define PART_SIZE       (0x1800)                                                    // 4K, and half of the second
#define HAS_THIRD       (CART_PAGE * 2)                                             // Longer than this

static char where[FS_MAXFILENAMESIZE+1] = "",title[CART_TITLE] = "";
static uint8_t *contents = NULL;                                                    // CART_MOST of it
static int length = 0;
static bool isAt4000 = false;
static uint8_t nothing[CART_PAGE];

const char *CARWhere(void) { return where; }
const char *CARTitle(void) { return title; }
bool CARIsIn(void) { return contents != NULL; }

uint8_t *CARPage(int page) {
    if (contents == NULL) { memset(nothing,0xFF,sizeof(nothing));return (page & 1) ? NULL : nothing; }
    if (isAt4000 && page >= 4) return (page & 1) ? NULL : contents + CART_PAGE;
    page &= 3;
    if (page & 1) return (page == 3 && length > HAS_THIRD) ? contents + CART_PAGE * 2 : NULL;
    if (isAt4000 && page == 2) return nothing;
    return contents + page / 2 * CART_PAGE;
}

const char *CARCheck(int32_t size) { return (size < SMALLEST) ? "the file is too short" : (size > CART_MOST) ? "the file is too long" : NULL; }

/**
 * @brief      Is its second part at 4000 ? It is for a 6K one, if more long branches go there than to 2000. (Some copies are 8K, with nothing in
 *             the last 2K, and then those are 6K too.)
 */
static bool _IsAt4000(const uint8_t *data,int size) {
    int there = 0,usual = 0;
    for (int i = PART_SIZE;i < size;i++) if (data[i] != data[PART_SIZE]) return false;
    if (size < PART_SIZE || size > HAS_THIRD) return false;
    for (int i = 0;i < PART_SIZE - 2;i++) {
        if ((data[i] & 0x1C) != 0x1C) continue;                                     // All of those are long branches.
        const int to = (data[i + 1] & 0x7F) << 8;
        if (to >= 0x4000 && to < PART_SIZE - CART_PAGE + 0x4000) there++;
        if (to >= 0x2000 && to < PART_SIZE - CART_PAGE + 0x2000) usual++;
    }
    return there > usual;
}

static void _Remove(void) {
    free(contents);contents = NULL;length = 0;isAt4000 = false;
    where[0] = title[0] = '\0';
}

const char *CARInsertData(const char *name,const uint8_t *data,int32_t size) {
    char newWhere[sizeof(where)];
    const char *problem = CARCheck(size);
    if (problem != NULL) return problem;
    if (memcmp(data,"PK\3\4",4) == 0) return "it is a zip file";
    uint8_t *copy = malloc(CART_MOST);
    if (copy == NULL) return "there is no memory for it";
    memset(copy,0xFF,CART_MOST);memcpy(copy,data,size);
    if (size < CART_PAGE) {
        int span = SMALLEST;
        while (span < size) span *= 2;
        for (int i = span;i < CART_PAGE;i++) copy[i] = copy[i - span];
    }
    snprintf(newWhere,sizeof(newWhere),"%s",name);                                  // (name may be where)
    _Remove();
    contents = copy;length = size;isAt4000 = _IsAt4000(data,size);
    strcpy(where,newWhere);
    const char *last = strrchr(where,'/');
    snprintf(title,sizeof(title),"%.32s",(last == NULL) ? where : last + 1);
    char *type = strrchr(title,'.');
    if (type != NULL && type != title) *type = '\0';
    return NULL;
}

const char *CARInsert(const char *name) {
    if (name[0] == '\0') { _Remove();return NULL; }
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return "can't open the file";
    const int32_t size = FSSize(h);
    const char *problem = CARCheck(size);
    uint8_t *data = (problem == NULL) ? malloc(size) : NULL;
    if (problem == NULL && data == NULL) problem = "there is no memory for it";
    if (problem == NULL && FSRead(h,data,size) != size) problem = "it can't be read";
    FSClose(h);
    if (problem == NULL) problem = CARInsertData(name,data,size);
    free(data);
    return problem;
}
