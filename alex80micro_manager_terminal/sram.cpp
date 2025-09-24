#include "sram.h"
#include <SPI.h>

#define SRAM_CS_BIT 0   // PB0 → 8
#define SRAM_CS_PORT PORTB
#define SRAM_CS_DDR  DDRB

//#define SPI_SPEED 1000000
#define SPI_SPEED 500000

inline void sramSelect() {
  SRAM_CS_PORT &= ~(1 << SRAM_CS_BIT); // LOW = seleziona chip
}

inline void sramDeselect() {
  SRAM_CS_PORT |= (1 << SRAM_CS_BIT);  // HIGH = deseleziona chip
}

void sramBegin() {
  SRAM_CS_DDR |= (1 << SRAM_CS_BIT);  // imposta come output
  SRAM_CS_PORT |= (1 << SRAM_CS_BIT); // porta HIGH (non selezionato)

  //SPI.begin();
  //SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0)); // fino a 20MHz
}

void sramSetMode(uint8_t mode) {
  sramSelect();
  SPI.transfer(0x01); // WRITE MODE REGISTER
  SPI.transfer(mode);
  sramDeselect();
}

void sramWriteByte(uint32_t address, uint8_t value) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  sramSelect();
  SPI.transfer(0x02); // WRITE
  SPI.transfer((address >> 16) & 0xFF);
  SPI.transfer((address >> 8) & 0xFF);
  SPI.transfer(address & 0xFF);
  SPI.transfer(value);
  sramDeselect();
  SPI.endTransaction();
}

uint8_t sramReadByte(uint32_t address) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  sramSelect();
  SPI.transfer(0x03); // READ
  SPI.transfer((address >> 16) & 0xFF);
  SPI.transfer((address >> 8) & 0xFF);
  SPI.transfer(address & 0xFF);
  uint8_t value = SPI.transfer(0x00);
  sramDeselect();
  SPI.endTransaction();

  return value;
}

void sramWriteBlock(uint32_t address, const uint8_t* data, size_t length) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  sramSelect();
  SPI.transfer(0x02); // WRITE command
  SPI.transfer((address >> 16) & 0xFF);
  SPI.transfer((address >> 8) & 0xFF);
  SPI.transfer(address & 0xFF);

  for (size_t i = 0; i < length; ++i) {
    SPI.transfer(data[i]);  // qui era tutto ok, ma meglio fare un test con array non const
  }

  sramDeselect();
  SPI.endTransaction();
}

void sramReadBlock(uint32_t address, uint8_t* buffer, size_t length) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  sramSelect();
  SPI.transfer(0x03); // READ command
  SPI.transfer((address >> 16) & 0xFF);
  SPI.transfer((address >> 8) & 0xFF);
  SPI.transfer(address & 0xFF);

  for (size_t i = 0; i < length; ++i) {
    buffer[i] = SPI.transfer(0x00);
  }

  sramDeselect();
  SPI.endTransaction();
}