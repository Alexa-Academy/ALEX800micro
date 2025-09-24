#ifndef SRAM_H
#define SRAM_H

#include <Arduino.h>

#define SRAM_MODE_BYTE        0x00
#define SRAM_MODE_SEQUENTIAL  0x40
#define SRAM_MODE_PAGE        0x80

void sramBegin();
void sramSetMode(uint8_t mode);

void sramWriteByte(uint32_t address, uint8_t value);
uint8_t sramReadByte(uint32_t address);

void sramWriteBlock(uint32_t address, const uint8_t* data, size_t length);
void sramReadBlock(uint32_t address, uint8_t* buffer, size_t length);

#endif