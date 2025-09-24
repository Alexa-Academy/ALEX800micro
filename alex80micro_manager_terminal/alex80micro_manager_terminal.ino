/*****************************************************
Sketch per Arduino UNO per ALEX80µ 
in fase di sviluppo
v 0.2

Primo video in cui si parla di ALEX80µ: https://youtu.be/Q2Qd3GqFMbY
Miglioramento con MCP23S17: https://youtu.be/cT4R-Uglb9U

Paolo Godino
Alexa Academy
2025

ALEX80µ scheda v 1.2

******************************************************/
#include <Arduino.h>
#include <Adafruit_MCP23X17.h>
#include <SPI.h>
#include <XModem.h>

#include "sram.h"

// --- definisci qui il tipo di callback
typedef void (*CommandHandler)(const char*);
// puntatore alla funzione di gestione
CommandHandler onCommand = nullptr;
void setCommandHandler(CommandHandler handler);

unsigned long resetMillis;
#define RESET_TIME_MS 1000 // 1 s

Adafruit_MCP23X17 mcp1;  // Primo chip su CS pin 10
Adafruit_MCP23X17 mcp2;  // Secondo chip su CS pin 9

XModem xmodem;
bool xmodem_process_block(void *blk_id, size_t idSize, byte *data, size_t dataSize);  // Trasferimento di file con protocollo XMODEM

#define MP1_A0     0
#define MP1_A1     1
#define MP1_A2     2
#define MP1_A3     3
#define MP1_A4     4
#define MP1_A5     5
#define MP1_A6     6
#define MP1_A7     8
#define MP1_A8     9
#define MP1_A9    10
#define MP1_A10   11
#define MP1_A11   12
#define MP1_A12   13
#define MP1_A13   14


#define MP2_RST     0   // GPA0
#define MP2_HALT    1   // GPA1
#define MP2_RFSH    2   // GPA2
#define MP2_M1      3   // GPA3
#define MP2_IOREQ   4   // GPA4
#define MP2_MREQ    5   // GPA5
#define MP2_WR      6   // GPA6
#define MP2_A14     8   // GPB0
#define MP2_A15     9   // GPB1
#define MP2_BUSREQ 10   // GPB2
#define MP2_BUSACK 11   // GPB3
#define MP2_RD     12   // GPB4



const char b64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

bool isEchoOn = true;
bool isComputerConnected = false;

unsigned int current_add = 0;
uint16_t startWriteAddress = 0;
uint16_t writeAddress = 0;
uint16_t bytesRemaining = 0;

unsigned int final_add = 0;

bool isWriting = false;
bool isWritingBinary = false;
bool isWritingBinaryFast = false;

byte data_read;

bool clockwasEnabled;

////////////////  DUMP REGISTRI ////////
#define INJECT_SIZE 27

int current_reg_index = 0;

volatile byte inject_code[INJECT_SIZE];
word inject_address = 0;
int inject_index = 0;
bool inject_mode = false;
bool inject_block_pending = false;
bool is_dumping = false;


bool busGranted=false; // Indica se si ha ricevuto l'accesso ai bus dello Z80


// --- Codice per l'iniezione dinamica dei registri ---

void prepareInjectCode(word returnPC) {
  // Genera istruzioni
  byte temp[] = {
    0xF5,       // PUSH AF
    0xC5,       // PUSH BC
    0xD5,       // PUSH DE
    0xE5,       // PUSH HL
    0xDD, 0xE5, // PUSH IX
    0xFD, 0xE5, // PUSH IY
    0x33,       // INC SP  AF
    0x33,       // INC SP
    0x33,       // INC SP  BC
    0x33,       // INC SP
    0x33,       // INC SP  DE
    0x33,       // INC SP
    0x33,       // INC SP  HL
    0x33,        // INC SP
    0x33,       // INC SP  IX
    0x33,       // INC SP
    0x33,        // INC SP  IY
    0x33,        // INC SP
    0xED, 0x73, 0, 0, // LD (0), SP
    0xC3, lowByte(returnPC), highByte(returnPC) 
  };

  for (int i = 0; i < INJECT_SIZE; ++i) {
    inject_code[i] = temp[i];
  }

  inject_index = 0;
  inject_mode = true;
  inject_block_pending = false;
  is_dumping = true;
  current_reg_index = 0;
}

///////////////


#define Z80_CLK   2

//#define Z80_D0    3
//#define Z80_D1    4
//#define Z80_D2    5
//#define Z80_D3    6
//#define Z80_D4    7
//#define Z80_D5    A3
//#define Z80_D6    A4
//#define Z80_D7    15

#define Z80_INT     A0
#define Z80_NMI     A1
#define Z80_WAIT    A2  


#define STOP_CLOCK     B00000000
#define PRESCALER_1    B00000001
#define PRESCALER_8    B00000010
#define PRESCALER_64   B00000011
#define PRESCALER_256  B00000100
#define PRESCALER_1024 B00000101

#define REQUEST_BUS_TIMEOUT_MS 1000  // 1 secondo

bool in_wait = false;
bool first_wait_logged = false;   // To log the T1 cycle when WAIT is active (LOW)
bool debug_mode = false;


#define READ_CHUNK_SIZE 300  // Dimensione pacchetto per l'invio del contenuto della memoria nella lettura binaria
volatile byte mem_data[READ_CHUNK_SIZE];

uint16_t rom_start_add = 0;
uint16_t rom_end_add = 0x7FFF;
uint16_t ram_start_add = 0x8000;
uint16_t ram_end_add = 0xFFFF;

volatile bool performReset = false;
volatile unsigned int tick = 0;


//volatile unsigned int count_tick = 0;
volatile unsigned int cycle = 0;

volatile bool z80_busak;
volatile bool z80_rfsh;
volatile bool z80_m1;
volatile bool z80_wr;
volatile bool z80_rd;
volatile bool z80_ioreq;
volatile bool z80_mreq;
volatile bool z80_halt;
volatile uint16_t z80_add;

volatile uint8_t z80_a_reg;
volatile uint8_t z80_f_reg;
volatile uint8_t z80_b_reg;
volatile uint8_t z80_c_reg;
volatile uint8_t z80_d_reg;
volatile uint8_t z80_e_reg;
volatile uint8_t z80_h_reg;
volatile uint8_t z80_l_reg;
volatile uint8_t z80_ixh_reg;
volatile uint8_t z80_ixl_reg;
volatile uint8_t z80_iyh_reg;
volatile uint8_t z80_iyl_reg;
volatile uint8_t z80_sph_reg;
volatile uint8_t z80_spl_reg;
volatile uint16_t z80_pc_reg;

unsigned int freq;

bool logEnabled = false;
bool clockEnabled = false;
bool clockFromArduino = true;

bool memFromArduino = false;

bool monitorEnabled=false;

// Usati per il dump dei registri con memoria esterna
bool dumpRequested=false;
bool intRequested=false;
bool dumpRunning=false;
volatile bool interruptCycleDetected = false;
volatile bool endMonitorDetected = false;
volatile bool busRequested = false;
uint8_t sp_for_read[2];
uint8_t reg_for_read[14];
uint16_t returnPC;
/////////////////////////////////////////

#define RAM_BUFFER_SIZE 256
#if (RAM_BUFFER_SIZE & (RAM_BUFFER_SIZE - 1)) != 0
#error RAM_BUFFER_SIZE must be a power of 2!
#endif

byte ramBuffer[RAM_BUFFER_SIZE];
word ramBufferStart = 0;
bool ramBufferDirty = false;

const byte demo_prog[] PROGMEM = {0xAF, 0xD3, 0x00, 0x3C, 0xC3, 0x01, 0x00 };
const byte demo_prog_ext[] PROGMEM = {0x3E, 0xF0, 0xED, 0x47, 0xFB, 0xAF, 0xD3, 0x00, 0x3C, 0xC3, 0x06, 0x80 };
const byte monitor_prog[] PROGMEM = { 0xf3, 0xed, 0x73, 0x50, 0xf0, 0xf5, 0xc5, 0xd5, 0xe5, 0xdd, 0xe5, 0xfd, 0xe5, 0xed, 0x7b, 0x50, 0xf0, 0xd3, 0x1f, 0xfb, 0xed, 0x4d };

volatile bool interruptAttached = false;

inline void addClockInterrupt() {
  if (!interruptAttached) {
    interruptAttached = true;
    attachInterrupt(digitalPinToInterrupt(Z80_CLK), clockTrigger, FALLING);
    //Serial.println(F("attachInterrupt"));
  }
}

inline void removeClockInterrupt() {
   if (interruptAttached) {
    interruptAttached = false;
    detachInterrupt(digitalPinToInterrupt(Z80_CLK));
   // Serial.println(F("detachInterrupt"));
  }
}

void manageClockInterrupt() {
  /*if (!clockFromArduino && !monitorEnabled && !memFromArduino && isWriting) {
    removeClockInterrupt();
  } else {
    addClockInterrupt();
  }*/

  if (memFromArduino) {
    if (!clockFromArduino && !monitorEnabled && isWriting) {
      removeClockInterrupt();
    } else {
      addClockInterrupt();
    }
  } else {
    removeClockInterrupt();
  }
}

void setClockFromArduino(bool save=true) {
  pinMode(Z80_CLK, OUTPUT);
  digitalWrite(Z80_CLK, LOW);  
  clockFromArduino=true;
  manageClockInterrupt();

  if (save) eeprom_save_clk_ard();
}

void setClockExternal(bool save=true) {
  pinMode(Z80_CLK, INPUT);
  clockFromArduino=false;
  manageClockInterrupt();

  if (save) eeprom_save_clk_ard();
}

void setMemFromArduino(bool save=true) {
  memFromArduino = true;
  manageClockInterrupt();

  if (save) eeprom_save_mem_ard();
}

void setMemExternal(bool save=true) {
  memFromArduino = false;

  manageClockInterrupt();
  if (save) eeprom_save_mem_ard();
}

void setMonitorEnabled() {
  monitorEnabled = true;
  manageClockInterrupt();
}

void setMonitorDisabled() {
  monitorEnabled = false;
  manageClockInterrupt();
}

void enableLog() {
  logEnabled = true;

  if (clockFromArduino && !memFromArduino) {
    addClockInterrupt();
  }

  //if (!clockFromArduino && !debug_mode) {
  //  activateClockInterrupt();
  //}
}

void disableLog() {
  logEnabled = false;

  if (clockFromArduino && !memFromArduino) {
    if (!debug_mode) {
      removeClockInterrupt();
    }
  }

  //if (!clockFromArduino && !debug_mode) {
  //   deactivateClockInterrupt();
  //}
}

void enableDebug() {
  debug_mode = true;

  if (clockFromArduino && !memFromArduino) {
    addClockInterrupt();
  }
}

void disableDebug() {
  debug_mode = false;
  in_wait = false;
  first_wait_logged = false;
  setWAIT(false);

  if (clockFromArduino && !memFromArduino) {
    if (!logEnabled) {
      removeClockInterrupt();
    }
  }
}

inline void setWAIT(bool active) {
  if (active) {
    PORTC &= ~(1 << PC2);  // LOW = attiva WAIT
    //Serial.println("WAIT ON");
  } else {
    PORTC |=  (1 << PC2);  // HIGH = disattiva WAIT 
    //Serial.println("WAIT OFF");
  }
}

void calcOCR(unsigned int freq, unsigned int* ocr, byte* prescalerMask) {
  long desiredFreq = freq;
  long prescaler;

  if (freq < 2) {
    prescaler = 256;
    *prescalerMask = PRESCALER_256;
  } else if (freq < 20) {
    prescaler = 64;
    *prescalerMask = PRESCALER_64;
  } else if (freq < 150) {
    prescaler = 8;
    *prescalerMask = PRESCALER_8;
  } else if (freq < 30000) {
    prescaler = 1;
    *prescalerMask = PRESCALER_1;
  } else {
    desiredFreq = 30000;
    prescaler = 1;
    *prescalerMask = PRESCALER_1;
  }
  
  *ocr = 16000000L / (prescaler * desiredFreq * 2) + 1;
}

void setClockFrequency(unsigned int f) {
  freq = f;
  eeprom_save_clk_freq();
}

void startClock() {
  clockEnabled = true;

  //tone(Z80_CLK, freq);

  PORTD |= (1 << PD2);   // CLK HIGH

  unsigned int ocr;
  byte prescalerMask;

  calcOCR(freq, &ocr, &prescalerMask);

  cli();

  TCCR1A = 0;
  TCCR1B = TCCR1B & B11100000 | B00001000 | prescalerMask;
  TCNT1 = 0;  // Inizializza il counter
  OCR1A = ocr;
  TIMSK1 = 0b00000010; // Abilita interrupt su conteggio OCR1A

  sei();
}

void stopClock() {
  clockEnabled = false;

  //noTone(Z80_CLK);
  //digitalWrite(Z80_CLK, LOW);

  cli();

  TCCR1A = 0;
  TCCR1B = TCCR1B & B11100000 | B00001000 | STOP_CLOCK;
  TCNT1 = 0;  // Inizializza il counter
  TIMSK1 = 0b00000000; // Disabilita interrupt

  sei();

  PORTD &= ~(1 << PD2);  // CLK LOW
}

bool requestBus() {
  //digitalWrite(Z80_BREQ, LOW);

  setBusreqLow();
  
  unsigned long curTime = millis();
  do {
    //bool bus_ack = digitalRead(Z80_BACK);
    bool bus_ack = mcp2.digitalRead(MP2_BUSACK);
    if (!bus_ack) { // E' attivo basso
      return true;
    } 
    delay(1);
    //delayMicroseconds(1);
  } while (millis() - curTime < REQUEST_BUS_TIMEOUT_MS);

  setBusreqHigh();
  Serial.println("Richiesta bus timeout");

  return false;
}

void releaseBus() {
  //digitalWrite(Z80_BREQ, HIGH);
  setBusreqHigh();
}

void setDataBusOutput(bool isOutput) {
  if (isOutput) {
    DDRD |= 0b11111000;   // set D3–D7 (Z80_D0–D4) as OUTPUT
    DDRC |= 0b00111000;   // set B0–B2 (Z80_D5–D7) as OUTPUT
  } else {
    DDRD &=  B00000111;  // set D3–D7 as INPUT
    PORTD &= B00000111; // Disabilita pull-up
    DDRC &=  B11000111;  // set B0–B2 as INPUT
    PORTC &= B11000111; // Disabilita pull-up
  }
}

inline void writeDataBus(uint8_t b) {
  // Scrive i bit 0–4 su PORTD (bit 3–7)
  PORTD = (PORTD & 0b00000111) | (b << 3);

  // Scrive i bit 5–7 su PC3–PC5 (A3–A5)
  PORTC = (PORTC & 0b00000111) | ((b & 0b11100000) >> 2); 
}

inline uint8_t readDataBus() {
  //Serial.println(F("readDataBus start"));
  byte d_low  = (PIND >> 3) & 0b00011111;  // Legge D0–D4 (bit 3–7 di PIND)
  byte d_high = PINC & 0b00111000;         // Legge D5–D7 (bit 3-5 di PINC)

  return (d_high << 2) | d_low; 
  //Serial.println(F("readDataBus end"));
}

void doReset() {
  setResetLow();
  //Serial.println("Attivo reset");
  if (interruptAttached) {
    performReset = true;
    cycle=0;
    z80_pc_reg = 0;
  } else {
    // gestito nel loop
    resetMillis = millis();
    performReset = true;
    //delay(1);
    //setResetHigh();
  }
}

// Clock cycle
ISR(TIMER1_COMPA_vect) {
  tick++;
  if (tick%2 == 0) {
    PORTD &= ~(1 << PD2);  // CLK LOW
    //fallingClockTriggerPending = true;
    //clockTriggerPending = true;
  } else {
    PORTD |= (1 << PD2);   // CLK HIGH
    //clockTriggerPending = true;
    //risingClockTriggerPending = true;
    //clockTriggerPending = true;
  }
}

void printSerialLog() {
  Serial.print(F("Clock #"));
  Serial.print(cycle);

  Serial.print("  AB: ");
  printHex4(z80_add);

  Serial.print(F("  DB: "));
  uint8_t data_bus = readDataBus();
  // Stampa ogni bit da D7 a D0
  for (int i = 7; i >= 0; --i) {
    Serial.print((data_bus >> i) & 1);
  }

  Serial.print(F(" ("));
  if (data_bus < 0x10) Serial.print(F("0"));
  Serial.print(data_bus, HEX);
  Serial.print(F(")  "));  

  Serial.print(F("   RD:"));
  Serial.print(z80_rd);

  Serial.print(F("   WR:"));
  Serial.print(z80_wr);

  Serial.print(F("   MREQ:"));
  Serial.print(z80_mreq);

  Serial.print(F("   IOREQ:"));
  Serial.print(z80_ioreq);

  Serial.print(F("   RFSH:"));
  Serial.print(z80_rfsh);

  Serial.print(F("   M1:"));
  Serial.print(z80_m1);

  Serial.print(F("   HALT:"));
  Serial.print(z80_halt);

  Serial.println(F(""));
}


volatile byte dataBus;


void clockTrigger() {
  if (memFromArduino) {
    clockTriggerMemArduino();
  } else {
    clockTriggerMemExternal();
  }
}


void clockTriggerMemArduino() {
  static bool lastM1 = HIGH;

  if (inject_block_pending) {
    inject_block_pending = false;
    setWAIT(true);
    in_wait = true;
  }

  cycle++;

  readMCPs();
  if (performReset && cycle > 7) {
    performReset = false;
    setResetHigh();
  }

  bool currentM1 = z80_m1;

  if (logEnabled && !isComputerConnected && (!in_wait || !first_wait_logged) && lastM1 == HIGH && currentM1 == LOW) {
    Serial.println();
  }

  if (debug_mode && !in_wait && !inject_mode && lastM1 == HIGH && currentM1 == LOW) {
    //setDemux(DEMUX_ST_WAIT);
    //digitalWrite(Z80_WAIT, LOW);
    //Serial.println("BLOCCO WAIT");
    //inject_block_pending = false;
    z80_pc_reg = z80_add;
    setWAIT(true);
    in_wait = true;
  }
  lastM1 = currentM1;

  //if (memFromArduino && !performReset) {
  if (!performReset) {
    if (z80_mreq == LOW && z80_rd == LOW) {
      //if (inject_mode) printSerialLog();
      if (inject_mode && z80_add >= inject_address && z80_add <= inject_address + INJECT_SIZE) {
        setDataBusOutput(true);

        inject_index = z80_add - inject_address;
        
        //Serial.print("Inject: add=");
        //Serial.println(z80_add, HEX);
        //Serial.print("   data=");
        //Serial.println(inject_code[inject_index], HEX); 
        //delayMicroseconds(60);  // Stabilizza il timing
        //delayMicroseconds(5);
        setWAIT(true);
        writeDataBus(inject_code[inject_index]);
        //delayMicroseconds(5);
        setWAIT(false);
        
      } else {
        if ( ( z80_add >= rom_start_add && z80_add <= rom_end_add ) || ( z80_add >= ram_start_add && z80_add <= ram_end_add )) {
          if (bufferNeedsUpdate(z80_add)) {
            //digitalWrite(Z80_WAIT, LOW);
            if (!in_wait) setWAIT(true);
          }
          setDataBusOutput(true);
          writeDataBus(bufferReadRAM(z80_add));
          if (!in_wait) setWAIT(false);
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:READ OUT OF MEMORY;")); else Serial.println(F("READ OUT OF MEMORY"));
        }
      }
    } else if (z80_mreq == LOW && z80_wr == LOW) {
      //if (inject_mode) printSerialLog();
      //Serial.println("Scrittura mem ");
      //if (dump_state == DUMP_READING && current_reg_index < REG_SIZE) {
      //if (dump_state == DUMP_READING) {
      if (inject_mode) {
        uint8_t val = readDataBus();
        switch(current_reg_index) {
          case 0:
            z80_a_reg = val;
            //Serial.print("A: ");
            //Serial.print(val, HEX);
            break;
          case 1:
            z80_f_reg = val;
            //Serial.print("  F: ");
            //Serial.print(val, HEX);
            break;
          case 2:
            z80_b_reg = val;
            //Serial.print("  B: ");
            //Serial.print(val, HEX);
            break;
          case 3:
            z80_c_reg = val;
            //Serial.print("  C: ");
            //Serial.print(val, HEX);
            break;
          case 4:
            z80_d_reg = val;
            // Serial.print("  D: ");
            //Serial.print(val, HEX);
            break;
          case 5:
            z80_e_reg = val;
            // Serial.print("  E: ");
            // Serial.print(val, HEX);
            break;
          case 6:
            z80_h_reg = val;
            // Serial.print("  H: ");
            //Serial.print(val, HEX);
            break;
          case 7:
            z80_l_reg = val;
            // Serial.print("  L: ");
            // Serial.println(val, HEX);
            break;
          case 8:
            z80_ixh_reg = val;
            break;
          case 9:
            z80_ixl_reg = val;
            break;
          case 10:
            z80_iyh_reg = val;
            break;
          case 11:
            z80_iyl_reg = val;
            break;
          case 12:
            z80_spl_reg = val;
            break;
          case 13:
            z80_sph_reg = val;
            break;
          default:
            Serial.print(F("  ?"));
            break;
        }

        ++current_reg_index;
      } else {
        if ( z80_add >= ram_start_add && z80_add <= ram_end_add ) {
          setDataBusOutput(false);
          dataBus = readDataBus();
          write_mem(z80_add, dataBus);
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:WRITE OUT OF RAM;")); else Serial.println(F("WRITE OUT OF RAM"));
        }
      }
    } else {
      setDataBusOutput(false);
    }
  }

  if (logEnabled && (!in_wait || !first_wait_logged)) {
    if (in_wait) first_wait_logged = true;
    
    if (isComputerConnected) {
      Serial.print(F("!LOG"));
      byte control = z80_rd<<5 | z80_wr<<4 | z80_ioreq<<3 | z80_mreq<<2 | z80_rfsh<<1 | z80_m1;
      encodeAndStreamLogBase64(highByte(z80_add), lowByte(z80_add), readDataBus(), control);
      Serial.print(F(";"));
    } else {
      printSerialLog();
    }
  }

  if (inject_mode && inject_index >= INJECT_SIZE-1) {
    inject_mode = false;
    //inject_index = 0;
    //in_wait = true;
    //setWAIT(true);
    inject_block_pending = true;
    //if (isComputerConnected) Serial.println("!OK;"); else Serial.println("OK");
    //Serial.println("Fine iniezione");
  
    if (isComputerConnected) {
      // Invia tutto in un colpo solo, opzionalmente con intestazione
      Serial.print(F("!DUMP"));
      encodeAndSendZ80RegistersBase64();
      Serial.print(F(";"));
    } else {
      Serial.print(F("A: "));
      printHex2(z80_a_reg);
      Serial.print(F("  B: "));
      printHex2(z80_b_reg);
      Serial.print(F("  C: "));
      printHex2(z80_c_reg);
      Serial.print(F("  D: "));
      printHex2(z80_d_reg);
      Serial.print(F("  E: "));
      printHex2(z80_e_reg);
      Serial.print(F("  H: "));
      printHex2(z80_h_reg);
      Serial.print(F("  L: "));
      printHex2(z80_l_reg);
      word ix = ((word)z80_ixh_reg << 8) | z80_ixl_reg;
      Serial.print(F("  IX: "));
      printHex4(ix);

      word iy = ((word)z80_iyh_reg << 8) | z80_iyl_reg;
      Serial.print(F("  IY: "));
      printHex4(iy);

      word sp = ((word)z80_sph_reg << 8) | z80_spl_reg;
      Serial.print(F("  SP: "));
      printHex4(sp);

      Serial.print(F("  PC: "));
      printHex4(z80_pc_reg);
      Serial.println();

      printFlags(z80_f_reg);
    }
  }
}

void clockTriggerMemExternal() {
  cycle++;

  readMCPs();

  if (performReset && cycle > 7) {
    performReset = false;
    setResetHigh();
  }

  static bool lastM1 = HIGH;

  if (busRequested) {
    bool bus_ack = mcp2.digitalRead(MP2_BUSACK);
    if (!bus_ack) {  // Attivo basso
      setAddCtrlBusOutput(true);

      continuousReadCycle(0xf050, sp_for_read, 2);

      uint16_t sp_val = (uint16_t)(sp_for_read[1])<<8 | sp_for_read[0];

      continuousReadCycle(sp_val-12, reg_for_read, 14);

      Serial.println();
      Serial.print(F("A: "));
      printHex2(reg_for_read[11]);
      Serial.print(F("  B: "));
      printHex2(reg_for_read[9]);
      Serial.print(F("  C: "));
      printHex2(reg_for_read[8]);
      Serial.print(F("  D: "));
      printHex2(reg_for_read[7]);
      Serial.print(F("  E: "));
      printHex2(reg_for_read[6]);
      Serial.print(F("  H: "));
      printHex2(reg_for_read[5]);
      Serial.print(F("  L: "));
      printHex2(reg_for_read[4]);
      uint16_t ix = ((uint16_t)reg_for_read[3] << 8) | reg_for_read[2];
      Serial.print(F("  IX: "));
      printHex4(ix);
      uint16_t iy = ((uint16_t)reg_for_read[1] << 8) | reg_for_read[0];
      Serial.print(F("  IY: "));
      printHex4(iy);

      Serial.print(F("  SP: "));
      printHex4(sp_val+2);

      Serial.print(F("  PC: "));
      returnPC = ((uint16_t)reg_for_read[13] << 8) | reg_for_read[12];
      printHex4(returnPC);
      Serial.println();

      printFlags(reg_for_read[10]);

      setAddCtrlBusOutput(false);
      setBusreqHigh();
    }
  }

  bool currentM1 = z80_m1;

  if (dumpRunning) {
    if (lastM1 == HIGH && currentM1 == LOW && z80_add == returnPC) {
      if (debug_mode) {
         setWAIT(true);
        in_wait = true;
      } else {
        setWAIT(false);
        in_wait = false;
      }
      dumpRunning = false;
    }
  } else {
    if (debug_mode && !dumpRequested && !intRequested && !in_wait && lastM1 == HIGH && currentM1 == LOW) {
      setWAIT(true);
      in_wait = true;
    }
  }

  if (dumpRequested) {
    dumpRequested = false;
    intRequested = true;
    
    endMonitorDetected = false;
    busRequested = false;
    interruptCycleDetected = false;
    interruptOutput(true);
    interruptWrite(false);
  }


  if (!dumpRunning && logEnabled && lastM1 == HIGH && currentM1 == LOW) {
    if (!isComputerConnected) Serial.println();
  }

  lastM1 = currentM1;

  if (z80_m1 == LOW && z80_ioreq == LOW) {
    if (!interruptCycleDetected) {
      interruptCycleDetected = true;
      intRequested = false;
      interruptOutput(false);

      setDataBusOutput(true);
      writeDataBus(0);

      dumpRunning = true;
    }
  } else {
    interruptCycleDetected = false;
    setDataBusOutput(false);
  }

  if (!endMonitorDetected && !busRequested && z80_ioreq == LOW && z80_wr == LOW)  {
    uint8_t half_add = z80_add&0xFF;
    if (half_add == 0x1f) {
      endMonitorDetected = true;
      busRequested = true;

      setBusreqLow();
    }
  }

  if (!dumpRunning && logEnabled && (!in_wait || !first_wait_logged)) {
    if (in_wait) first_wait_logged = true;
    
    if (isComputerConnected) {
      Serial.print(F("!LOG"));
      byte control = z80_rd<<5 | z80_wr<<4 | z80_ioreq<<3 | z80_mreq<<2 | z80_rfsh<<1 | z80_m1;
      encodeAndStreamLogBase64(highByte(z80_add), lowByte(z80_add), readDataBus(), control);
      Serial.print(F(";"));
    } else {
      printSerialLog();
    }
  }
}

void readMCPs() {
  uint8_t data_mcp1a = mcp1.readGPIO(0);
  uint8_t data_mcp1b = mcp1.readGPIO(1);
  uint8_t data_mcp2a = mcp2.readGPIO(0);
  uint8_t data_mcp2b = mcp2.readGPIO(1);
  z80_add = 0;

  // A0–A6 (7 bit) da MCP1 porta A
  //data = mcp1.readPort(MCP23017Port::A);
  //data = mcp_readRegister(MCP1, MCP_GPIOA);
 // Serial.println(data, HEX);
  z80_add |= (data_mcp1a & 0x7F); // A0–A6
  

  // A7–A13 (7 bit) da MCP1 porta B
  //data = mcp1.readPort(MCP23017Port::B);
  //data = mcp_readRegister(MCP1, MCP_GPIOB);
  z80_add |= ((uint16_t)(data_mcp1b  & 0x7F) << 7); // A7–A13

  // A14–A15 da MCP2 porta B
  //data = mcp2.readPort(MCP23017Port::B);
  //data = mcp_readRegister(MCP2, MCP_GPIOB);
  
  z80_add |= ((uint16_t)(data_mcp2b & 0x03) << 14); // A14–A15
  z80_busak = data_mcp2b & 0x08;   // GPB3 - BUSACK
  z80_rd = data_mcp2b & 0x10;      // GPB4 - RD

  //uint8_t ctrl = mcp2.readPort(MCP23017Port::A);
  //uint8_t ctrl = mcp_readRegister(MCP2, MCP_GPIOA);
  z80_halt = data_mcp2a & 0x02;   // GPA1 - HALT
  z80_rfsh = data_mcp2a & 0x04;   // GPA2 - RFSH
  z80_m1 = data_mcp2a & 0x08;     // GPA3 - M1
  z80_ioreq = data_mcp2a & 0x10;  // GPA4 - IOREQ
  z80_mreq = data_mcp2a & 0x20;   // GPA5 - MREQ
  z80_wr = data_mcp2a & 0x40;     // GPA5 - WR   
}

bool bufferNeedsUpdate(word address) {
  return (address < ramBufferStart || address >= ramBufferStart + RAM_BUFFER_SIZE);
}

byte bufferReadRAM(word address) {
  //if (inject_mode && address == inject_address + inject_index && inject_index < INJECT_SIZE) {
  //if (inject_mode && inject_index < INJECT_SIZE) {
 /* if (inject_mode && address >= inject_address && address <= inject_address + INJECT_SIZE) {
    inject_index = address - inject_address;
    //inject_address = address;
    //Serial.print("Inject: add=");
    //Serial.println(address);
    //Serial.print("   data=");
    //Serial.println(inject_code[inject_index], HEX); å
    //delayMicroseconds(60);  // Stabilizza il timing
    return inject_code[inject_index];
  } else {*/
    if (bufferNeedsUpdate(address)) {
      if (ramBufferDirty) commitRAMBuffer();
      ramBufferStart = address & ~(RAM_BUFFER_SIZE - 1);
      //readBufferFast(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE);
      sramReadBlock(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE);
    }
    return ramBuffer[address - ramBufferStart];
 // }
}

/*
byte bufferReadRAM(word address) {
  if (address < ramBufferStart || address >= ramBufferStart + RAM_BUFFER_SIZE) {
    if (ramBufferDirty) commitRAMBuffer();
    ramBufferStart = address & ~(RAM_BUFFER_SIZE - 1);
    readBufferFast(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE);
  }
  return ramBuffer[address - ramBufferStart];
}
*/

void write_mem(word address, byte data) {
  if (address < ramBufferStart || address >= ramBufferStart + RAM_BUFFER_SIZE) {
    // Nuova finestra: scrivi il buffer precedente, se necessario
    if (ramBufferDirty) commitRAMBuffer();
    ramBufferStart = address & ~(RAM_BUFFER_SIZE - 1); // allineamento su RAM_BUFFER_SIZE
    //readBufferFast(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE); // leggi la finestra corrente
    sramReadBlock(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE); // leggi la finestra corrente
  }

  ramBuffer[address - ramBufferStart] = data;
  ramBufferDirty = true;
}

void commitRAMBuffer() {
  //writeBufferFast(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE);
  sramWriteBlock(ramBufferStart, ramBuffer, RAM_BUFFER_SIZE);
  ramBufferDirty = false;
}

void processFastWriteBase64(const char* line) {
  while (*line && bytesRemaining > 0) {
    // Decodifica 4 caratteri base64 → 3 byte
    char c0 = *line++;
    char c1 = *line++;
    char c2 = *line++;
    char c3 = *line++;

    if (!c0 || !c1 || !c2 || !c3) break;

    uint8_t b[4];
    for (int i = 0; i < 4; i++) {
      char ch = (i == 0) ? c0 : (i == 1 ? c1 : (i == 2 ? c2 : c3));
      if (ch >= 'A' && ch <= 'Z') b[i] = ch - 'A';
      else if (ch >= 'a' && ch <= 'z') b[i] = ch - 'a' + 26;
      else if (ch >= '0' && ch <= '9') b[i] = ch - '0' + 52;
      else if (ch == '+') b[i] = 62;
      else if (ch == '/') b[i] = 63;
      else if (ch == '=') b[i] = 0;
    }

    if (bytesRemaining > 0) {
      byte d = (b[0] << 2) | (b[1] >> 4);
      if (memFromArduino) write_mem(writeAddress++, d); else writeRAM(writeAddress++, d);
      bytesRemaining--;
    }

    if (bytesRemaining > 0 && c2 != '=') {
      byte d = (b[1] << 4) | (b[2] >> 2);
      if (memFromArduino) write_mem(writeAddress++, d); else writeRAM(writeAddress++, d);
      bytesRemaining--;
    }

    if (bytesRemaining > 0 && c3 != '=') {
      byte d = (b[2] << 6) | b[3];
      if (memFromArduino)  write_mem(writeAddress++, d); else writeRAM(writeAddress++, d);
      bytesRemaining--;
    }
  }

  if (bytesRemaining == 0) {
    isWritingBinaryFast = false;
    Serial.println(F("!STATUS4;")); 

    if (!memFromArduino) {
      setAddCtrlBusOutput(false);

      releaseBus();
      busGranted = false;
    }
  } else {
    if ((current_add - startWriteAddress) % 60 == 0)  Serial.println(F("!STATUS5;"));
  }
}

void testSRAM() {
  sramBegin();

  sramSetMode(0x40); // modalità sequenziale

  uint8_t buffer[16];
  for (int i = 0; i < 16; i++) buffer[i] = i;

  sramWriteBlock(0x0000, buffer, 16);

  for (int i = 0; i < 16; i++) buffer[i] = 0;
  sramReadBlock(0x0000, buffer, 16);

  for (int i = 0; i < 16; i++) {
    Serial.print("Byte ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(buffer[i], HEX);
  }
}

void setup() {
  Serial.begin(19200);
  while (!Serial) {;}

  setCommandHandler(myCommandHandler);

  xmodem.begin(Serial, XModem::ProtocolType::XMODEM);
  xmodem.setRecieveBlockHandler(xmodem_process_block);

  //xmodem.setDataSize(1024);
  //xmodem.setIdSize(2);  // ID su 2 byte
  //xmodem.setBlockLookupHandler(block_lookup_cb);

  //SPI.begin();        // già inizializzato dalla libreria SRAM

  init_mcp();

  sramBegin();
  //sramSetMode(SRAM_MODE_SEQUENTIAL);

  //i2c_init();

  //mcp_writeRegister(MCP1, MCP_IODIRA, 0b01111111);   // Port A all input except PA7 
  //mcp_writeRegister(MCP1, MCP_IODIRB, 0b01111111);   // Port B all input except PA7 
  //mcp_writeRegister(MCP2, MCP_IODIRA, 0b01111110);
  //mcp_writeRegister(MCP2, MCP_IODIRB, 0b00011011);


  //Wire.begin();
  //TWBR = 12;
  //mcp1.init();
  //mcp2.init();

 // mcp1.portMode(MCP23017Port::A, 0b01111111);  // Port A all input except PA7 
  //mcp1.portMode(MCP23017Port::B, 0b01111111);  // Port B all input except PA7 

 // mcp2.portMode(MCP23017Port::A, 0b01111110); 
 // mcp2.portMode(MCP23017Port::B, 0b00011011); 

  setDataBusOutput(false);

  pinMode(Z80_INT, INPUT);
  pinMode(Z80_NMI, OUTPUT);
  digitalWrite(Z80_NMI, HIGH);

  DDRC |= (1 << PC2);  // Z80_WAIT come output
  setWAIT(false);

  setBusreqHigh();

  eeprom_init();

  doReset();
 
  //setClockFrequency(50);

  // Carica il programma demo in memoria
  for (int i=0; i<sizeof(demo_prog); ++i) write_mem(i, pgm_read_byte(&demo_prog[i]));

   /*sramSetMode(SRAM_MODE_BYTE);
  sramWriteByte(0, 0x3c);
  sramWriteByte(1, 0x12);
  sramWriteByte(2, 0xf3);

 byte b;
  b = sramReadByte(0),
  Serial.println(b, HEX);
  b = sramReadByte(1),
  Serial.println(b, HEX);
  b = sramReadByte(2),
  Serial.println(b, HEX);
  b = sramReadByte(3),
  Serial.println(b, HEX);  */

  //testSRAM();

  if (!isComputerConnected) Serial.println("OK");
}

void read_mem(word start, word len) {
  uint32_t cur_add = start;
  uint32_t endAddress = (uint32_t)start + (uint32_t)len;  // può "sforare" 0xFFFF!

  // Se il range sfora la memoria a 16 bit, limitiamo a 0x10000
  if (endAddress > 0x10000UL) {
    endAddress = 0x10000UL;
  }

  clockwasEnabled = clockEnabled;
  if (clockwasEnabled) stopClock();

  while (cur_add < endAddress) {
    unsigned int chunkSize = min(16, endAddress - cur_add);

    printHex4(cur_add);  // stampa indirizzo allineato
    Serial.print(F(":  "));

    // Parte HEX
    for (int i = 0; i < 16; ++i) {
      if (cur_add + i < endAddress) {

        //byte val = mem[cur_add + i];
        byte val = bufferReadRAM(cur_add + i);
        printHex2(val);
      //  if (val < 0x10) Serial.print(F("0"));
      //  Serial.print(val, HEX);
      } else {
        Serial.print(F("  "));
      }

      Serial.print(F(" "));
      if (i == 7) Serial.print(F(" "));  // spazio centrale
    }

    Serial.print(F(" "));

    // Parte ASCII
    for (int i = 0; i < 16; ++i) {
      if (cur_add + i < endAddress) {
        //byte val = mem[cur_add + i];
        byte val = bufferReadRAM(cur_add + i);
        if (isprint(val)) {
          Serial.write(val);
        } else {
          Serial.print(F("."));
        }
      } else {
        Serial.print(F(" "));
      }
    }

    Serial.println();
    cur_add += 16;

    if (cur_add > 0xFFFF) break;
  }

  if (clockwasEnabled) startClock();
}

void read_mem_ext(word start, word len) {
  busGranted = requestBus();
  if (busGranted) {
    if (len > 0) {
      // Il clock deve essere attivo altrimenti non viene rilasciato il bus ma poi durante la lettura viene fermato perché altrimenti
      // Arduino ha difficoltà a mantenere il clock attivo (anche a frequenze basse) e gestire il bus SPI
      if (clockFromArduino) stopClock();  

      setAddCtrlBusOutput(true);

      unsigned long currentAddress = start;
      uint32_t endAddress = (uint32_t)start + (uint32_t)len;  // può "sforare" 0xFFFF!

      // Se il range sfora la memoria a 16 bit, limitiamo a 0x10000
      if (endAddress > 0x10000UL) {
        endAddress = 0x10000UL;
      }

      while (currentAddress < endAddress) {
        unsigned int chunkSize = min(16, endAddress - currentAddress);

        continuousReadCycle(currentAddress, mem_data, chunkSize);

        printHex4(currentAddress);  // stampa indirizzo allineato
        Serial.print(F(":  "));

        // HEX
        for (int i = 0; i < 16; ++i) {
          if (i < chunkSize) {
            byte val = mem_data[i];
            if (val < 0x10) Serial.print(F("0"));
            Serial.print(val, HEX);
          } else {
            Serial.print(F("  "));
          }

          Serial.print(F(" "));
          if (i == 7) Serial.print(F(" "));
        }

        Serial.print(F(" "));

        // ASCII
        for (int i = 0; i < 16; ++i) {
          if (i < chunkSize) {
            uint8_t val = mem_data[i];
            Serial.write(isprint(val) ? val : '.');
          } else {
            Serial.print(F(" "));
          }
        }

        Serial.println();
        currentAddress += chunkSize;

        if (currentAddress > 0xFFFF) break;  // non andare oltre lo spazio a 16 bit
      }
    }

    setAddCtrlBusOutput(false);

    if (clockFromArduino) startClock();

    releaseBus();
    busGranted = false;
  } else {
    if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.print(F("BUS NOT GRANTED, CANNOT READ"));
  }
}

void read_mem_binary(word start, word len) {
  unsigned int numReadCycle = len / READ_CHUNK_SIZE + 1;
  unsigned int chunk_len = READ_CHUNK_SIZE;
  unsigned int last_len = len - (numReadCycle - 1) * READ_CHUNK_SIZE;

  if (isComputerConnected) Serial.print(F("!STATUS1;"));

  bool clockwasEnabled = clockEnabled;
  if (clockwasEnabled) stopClock();

  for (int i = 0; i < numReadCycle; ++i) {
    if (i == numReadCycle - 1) {
      chunk_len = last_len;
    }

    encodeAndStreamBase64(start + i * READ_CHUNK_SIZE, chunk_len); 
  }

  if (isComputerConnected) Serial.println(F("!STATUS2;")); else Serial.println(F("\nOK"));

  if (clockwasEnabled) startClock();
}

void read_mem_binary_ext(word start, word len) {
  busGranted = requestBus();

  if (busGranted) {
    if (len > 0) {
      if (isComputerConnected) Serial.print(F("!STATUS1;"));

      setAddCtrlBusOutput(true);

      if (len < READ_CHUNK_SIZE) {
        continuousReadCycle(start, mem_data, len);

        //encodeAndStreamBase64(mem_data, len);
        encodeAndStreamBase64(start, len);
      } else {
        unsigned int numReadCycle = len / READ_CHUNK_SIZE + 1;  // Si fanno letture di gruppi di 300 byte e si inviano sulla seriale
        
        for (int i=0; i < numReadCycle; ++i) {
          continuousReadCycle(start + i * READ_CHUNK_SIZE, mem_data, READ_CHUNK_SIZE);

          //encodeAndStreamBase64(mem_data, READ_CHUNK_SIZE);
          encodeAndStreamBase64(start + i * READ_CHUNK_SIZE, READ_CHUNK_SIZE);
        }
      }

      setAddCtrlBusOutput(false);

      if (isComputerConnected) Serial.println(F("!STATUS2;")); else Serial.println(F("\nOK"));
    } else {
      if (isComputerConnected) Serial.println(F("!ERROR:LEN MUST BE GREATER THAN 0;")); else Serial.print(F("LEN MUST BE GREATER THAN 0"));
    }
  } else {
    if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.print(F("BUS NOT GRANTED, CANNOT READ"));
  }

  releaseBus();
  busGranted = false;
}

void setAddCtrlBusOutput(bool isOutput) {
  mcp1.pinMode(MP1_A0, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A1, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A2, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A3, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A4, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A5, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A6, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A7, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A8, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A9, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A10, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A11, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A12, isOutput?OUTPUT:INPUT);
  mcp1.pinMode(MP1_A13, isOutput?OUTPUT:INPUT);
  mcp2.pinMode(MP2_A14, isOutput?OUTPUT:INPUT);
  mcp2.pinMode(MP2_A15, isOutput?OUTPUT:INPUT);

  mcp2.pinMode(MP2_MREQ, isOutput?OUTPUT:INPUT);
  mcp2.pinMode(MP2_RD, isOutput?OUTPUT:INPUT);
  mcp2.pinMode(MP2_WR, isOutput?OUTPUT:INPUT);;
}

void writeAddressBus(word w) {
  mcp1.writeGPIO(w & 0x7F, 0);  // A0–A6
  //mcp1.writeGPIO((w & 0x2F0, 1) >> 7, 1);  // A7–A13
  mcp1.writeGPIO((w >> 7) & 0x7F, 1);
  //mcp2.digitalWrite(MP2_A14, w&4000);   // A14
  //mcp2.digitalWrite(MP2_A15, w&8000);   // A15
  // A14 → MCP2 GPB0
  mcp2.digitalWrite(MP2_A14, (w & 0x4000) ? HIGH : LOW);

  // A15 → MCP2 GPB1
  mcp2.digitalWrite(MP2_A15, (w & 0x8000) ? HIGH : LOW);
}

void continuousReadCycle(word address, byte* data, unsigned int size) {
  mcp2.digitalWrite(MP2_WR, 1);
  writeAddressBus(address);
  delayMicroseconds(1);

  mcp2.digitalWrite(MP2_MREQ, 0);
  mcp2.digitalWrite(MP2_RD, 0);

  for (unsigned int idx = 0; idx < size; ++idx) {
    writeAddressBus(address + idx);
    delayMicroseconds(1);
    data[idx] = readDataBus();
  }

  mcp2.digitalWrite(MP2_RD, 1);
  mcp2.digitalWrite(MP2_MREQ, 1);
  delayMicroseconds(1);
}

void writeRAM(uint16_t address, uint8_t data) {
  writeAddressBus(address);
  delayMicroseconds(3);
  mcp2.digitalWrite(MP2_RD, 1);
  delayMicroseconds(3);
  mcp2.digitalWrite(MP2_MREQ, 0);
  delayMicroseconds(3);
  setDataBusOutput(true);
  writeDataBus(data);
  delayMicroseconds(3);
  mcp2.digitalWrite(MP2_WR, 0);
  delayMicroseconds(1);
  mcp2.digitalWrite(MP2_WR, 1);
  delayMicroseconds(3);
  setDataBusOutput(false);
  delayMicroseconds(3);
  mcp2.digitalWrite(MP2_MREQ, 1);
  delayMicroseconds(3);
}

void encodeAndStreamBase64(unsigned int address, unsigned int length) {
  byte in[3];
  char out[4];

  for (unsigned int i = 0; i < length; i += 3) {
    // Carica 1-3 byte dalla memoria
    if (memFromArduino) {
      in[0] = bufferReadRAM(address + i);
      in[1] = (i + 1 < length) ? bufferReadRAM(address + i + 1) : 0;
      in[2] = (i + 2 < length) ? bufferReadRAM(address + i + 2) : 0;
    } else {
      in[0] = mem_data[address + i];
      in[1] = (i + 1 < length) ? mem_data[address + i + 1] : 0;
      in[2] = (i + 2 < length) ? mem_data[address + i + 2] : 0;
    }

    // Codifica base64 (manuale, evita libreria)
    out[0] = b64_table[(in[0] & 0xFC) >> 2];
    out[1] = b64_table[((in[0] & 0x03) << 4) | ((in[1] & 0xF0) >> 4)];
    out[2] = (i + 1 < length) ? b64_table[((in[1] & 0x0F) << 2) | ((in[2] & 0xC0) >> 6)] : '=';
    out[3] = (i + 2 < length) ? b64_table[in[2] & 0x3F] : '=';

    Serial.print(F("!DATA"));
    Serial.write(out, 4);  // Invia subito 4 caratteri base64
    Serial.print(F(";"));
  }
}

void encodeAndStreamLogBase64(uint8_t addbus_hi, uint8_t addbus_lo, uint8_t databus, uint8_t control) {
  char out[8];

  // Codifica i primi 3 byte: addbus_hi, addbus_lo, databus
  out[0] = b64_table[(addbus_hi & 0xFC) >> 2];
  out[1] = b64_table[((addbus_hi & 0x03) << 4) | ((addbus_lo & 0xF0) >> 4)];
  out[2] = b64_table[((addbus_lo & 0x0F) << 2) | ((databus & 0xC0) >> 6)];
  out[3] = b64_table[databus & 0x3F];

  // Codifica il quarto byte (control) + padding
  out[4] = b64_table[(control & 0xFC) >> 2];
  out[5] = b64_table[(control & 0x03) << 4];
  out[6] = '=';
  out[7] = '=';

  Serial.write(out, 8); // Invia gli 8 caratteri base64
}

void encodeAndSendZ80RegistersBase64() {
  char encoded[28]; // // 17 byte → ceil(17 / 3) * 4 = 24 caratteri base64
  int ei = 0; // indice nell'array encoded

  // Funzione lambda inline per codificare 3 byte
  auto encodeBlock = [&](uint8_t b0, uint8_t b1, uint8_t b2, int validBytes) {
    encoded[ei++] = b64_table[(b0 & 0xFC) >> 2];
    encoded[ei++] = b64_table[((b0 & 0x03) << 4) | ((b1 & 0xF0) >> 4)];
    encoded[ei++] = (validBytes > 1) ? b64_table[((b1 & 0x0F) << 2) | ((b2 & 0xC0) >> 6)] : '=';
    encoded[ei++] = (validBytes > 2) ? b64_table[b2 & 0x3F] : '=';
  };

  // Codifica 13 byte totali in blocchi da 3
  encodeBlock(z80_a_reg, z80_b_reg, z80_c_reg, 3);
  encodeBlock(z80_d_reg, z80_e_reg, z80_h_reg, 3);
  encodeBlock(z80_l_reg, z80_ixh_reg, z80_ixl_reg, 3);
  encodeBlock(z80_iyh_reg, z80_iyl_reg, z80_sph_reg, 3);
  encodeBlock(z80_spl_reg, z80_f_reg, highByte(z80_pc_reg), 3);
  encodeBlock(lowByte(z80_pc_reg), 0, 0, 1);  // solo un byte valido (PC LO)

  // Invia tutto in un colpo solo, opzionalmente con intestazione
  Serial.write(encoded, ei);
}

bool xmodem_process_block(void *blk_id, size_t idSize, byte *data, size_t dataSize) {
  for(int i = 0; i < dataSize; ++i) {
    if (memFromArduino) write_mem(current_add++, data[i]); else writeRAM(current_add++, data[i]);
  }

  return true; 
}

void loop() {
  //serialLoop();
  readCommandNonBlocking();

  if (performReset && !interruptAttached) {
    if (millis() - resetMillis > RESET_TIME_MS) {
      performReset = false;
      setResetHigh();
      //Serial.println("Fine reset");
    }
  }
}
