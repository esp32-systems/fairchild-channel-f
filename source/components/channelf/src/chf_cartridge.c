// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      chf_cartridge.c
//      Purpose :   The Channel F's cartridges.
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Files are copies of the ROM, which is at $0800, and up from there. The first byte is $55, or the console doesn't run it. Most are 2K,
//      and some have memory as well :
//
//          2800-2FFF   2K. The chess cartridge has it, and those people make now. It is there for any that doesn't reach so far
//          20-27       Ports : a chip of 1K bits, in Maze and Hangman. Two latches have its address and what to write, and any cartridge
//                      has it here, as no other uses the ports
//
//      The chip is a 2102. The first of its ports, 20 or 24, is :
//
//          bit 0       1 writes what bit 3 is, and 0 reads
//          1, 2        bits 3 and 2 of the address
//          7           When reading, what was read
//
//      and the second has the rest of the address, 0 and 1 in bits 0 and 4, and 4 to 9 in bits 1, 2, 3, 5, 6 and 7.
//
//      A file too big for all of the memory is a multi-cartridge : 8K banks at $0800, of which a write to $3000-$3FFF chooses one with bits 0-4, and
//      its second half as well with bit 5. (It has 2K at $2800 too.)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "chf_module.h"

#define PAGE            (256)
#define RAM_ADDRESS     (0x2800)
#define RAM_SIZE        (0x0800)
#define BITS            (1024)                                                      // In the 2102
#define BANK            (0x2000)
#define HALF_BANK       (0x1000)

static char where[FS_MAXFILENAMESIZE+1] = "",title[CART_TITLE] = "";
static uint8_t *contents = NULL;
static int length = 0;
static uint8_t ram[RAM_SIZE];
static int bank = 0;                                                                // Where $0800 is in the file
static uint8_t bits[BITS],ports[2];
static int bitAddress = 0;

const char *CARWhere(void) { return where; }
const char *CARTitle(void) { return title; }
bool CARIsIn(void) { return contents != NULL; }

static bool _HasBanks(void) { return length > CART_PLAIN; }

bool CARIsRAM(int page) {
    const int a = page * PAGE;
    return contents != NULL && a >= RAM_ADDRESS && a < RAM_ADDRESS + RAM_SIZE && (_HasBanks() || CART_ADDRESS + length <= RAM_ADDRESS);
}

uint8_t *CARPage(int page) {
    if (contents == NULL) return NULL;
    if (CARIsRAM(page)) return ram + page * PAGE - RAM_ADDRESS;
    const int offset = page * PAGE - CART_ADDRESS;
    if (_HasBanks()) return (offset < BANK && bank + offset < length) ? contents + bank + offset : NULL;
    return (offset < length) ? contents + offset : NULL;
}

bool CARSetBank(uint8_t data) {
    if (!_HasBanks()) return false;
    const int was = bank;
    bank = (data & 0x1F) * BANK + ((data & 0x20) ? HALF_BANK : 0);
    return bank != was;
}

uint8_t CARIn(uint8_t port) {
    if (contents == NULL) return 0;
    if (port & 1) return ports[1];
    return (ports[0] & 1) ? ports[0] : (ports[0] & 0x7F) | (bits[bitAddress] << 7);
}

void CAROut(uint8_t port,uint8_t data) {
    ports[port & 1] = data;
    if (port & 1) {
        bitAddress = (bitAddress & 0x0C) | (data & 1) | ((data >> 3) & 2) | ((data & 0x0E) << 3) | ((data & 0xE0) << 2);
    } else {
        bitAddress = (bitAddress & 0x3F3) | (data & 4) | ((data & 2) << 2);
        if (data & 1) bits[bitAddress] = (data >> 3) & 1;
    }
}

void CARReset(void) {
    memset(ram,0,sizeof(ram));memset(bits,0,sizeof(bits));
    ports[0] = ports[1] = 0;bank = bitAddress = 0;
}

const char *CARCheck(uint8_t first,int32_t size) {
    if (size < PAGE) return "the file is too short";
    if (size > CART_MOST) return "the file is too long";
    return (first != CART_FIRST_BYTE) ? "not a cartridge" : NULL;
}

static void _Remove(void) {
    free(contents);contents = NULL;length = 0;
    where[0] = title[0] = '\0';
}

const char *CARInsertData(const char *name,const uint8_t *data,int32_t size) {
    char newWhere[sizeof(where)];
    const char *problem = CARCheck(data[0],size);
    if (problem != NULL) return problem;
    uint8_t *copy = malloc(size + PAGE);                                            // (Part of a page has nothing after it.)
    if (copy == NULL) return "there is no memory for it";
    memcpy(copy,data,size);memset(copy + size,0xFF,PAGE);
    snprintf(newWhere,sizeof(newWhere),"%s",name);                                  // (name may be where)
    _Remove();
    contents = copy;length = size;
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
    const char *problem = (size < PAGE) ? "the file is too short" : (size > CART_MOST) ? "the file is too long" : NULL;
    uint8_t *data = (problem == NULL) ? malloc(size) : NULL;
    if (problem == NULL && data == NULL) problem = "there is no memory for it";
    if (problem == NULL && FSRead(h,data,size) != size) problem = "it can't be read";
    FSClose(h);
    if (problem == NULL) problem = CARInsertData(name,data,size);
    free(data);
    return problem;
}
