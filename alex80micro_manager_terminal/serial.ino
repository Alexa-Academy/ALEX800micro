#include "Arduino.h"

#define CMD_READ  "r"
#define CMD_READ_BIN  "rb"
#define CMD_WRITE "w"
#define CMD_WRITE_BIN "wb"
//#define CMD_WRITE_BIN_FAST "wbf"
#define CMD_SET_ECHO "echo"
#define CMD_SET_COMPUTER_CONNECTED "cc"
#define CMD_SET_HUMAN_CONNECTED "hc"
#define CMD_SET_CLOCK_FREQ "sclk"
#define CMD_CLOCK "clk"
#define CMD_LOG "log"
#define CMD_DEBUG "debug"
#define CMD_STEP "s"
#define CMD_RESET "reset"
#define CMD_DUMP "d"
#define CMD_MEM_SEL "mem"
#define CMD_GET_INFO "info"
#define CMD_NMI "nmi"
#define CMD_MONITOR "monitor"
#define CMD_HELP "?"

#define BACKSPACE 0x08
#define DEL 0x7F

uint8_t linelen = 0;
//#define LINEBUF_SIZE   100
//char linebuf[LINEBUF_SIZE];

//#define COMMANDSIZE 64
#define COMMANDSIZE 100
char cmdbuf[COMMANDSIZE];
uint8_t cmdIndex = 0;

void readCommand() {
  /*while (Serial.available()) {
    char c = Serial.read();

    if (isEchoOn) Serial.print(c);

    if (c == '\n' || c == '\r') {
      cmdbuf[cmdIndex] = '\0';
      cmdIndex = 0;
      cmdReady = true;
      Serial.println();
      return;
    }

    if (cmdIndex < COMMANDSIZE - 1) {
      cmdbuf[cmdIndex++] = c;
    }
  }*/

/*
  memset(cmdbuf, 0, COMMANDSIZE);  // azzera tutto il buffer
  int idx = 0;

  while (idx < (COMMANDSIZE - 1)) { // lascia spazio per '\0'
    while (!Serial.available());   // aspetta dati
    char c = Serial.read();
    
    if (isEchoOn) Serial.print(c);

    if (c == '\n' || c == '\r') {
      break;
    }

    cmdbuf[idx++] = c;
  }

  cmdbuf[idx] = '\0';  // chiusura stringa
  Serial.println();
  */

  memset(cmdbuf, 0, COMMANDSIZE);  // azzera tutto il buffer
  int idx = 0;

  while (idx < (COMMANDSIZE - 1)) { // lascia spazio per '\0'
    while (!Serial.available());   // aspetta dati
    char c = Serial.read();
    Serial.println(c);

    if (c >= 32 && c != 127) { // caratteri stampabili (escludendo DEL)
      if (isEchoOn) Serial.print(c);
      cmdbuf[idx++] = c;
    } else if (c == '\n' || c == '\r') { // gestione invio
      break;
    } else if (c == 0x08 || c == 0x7F) {    // gestione backspace e DEL
      if (idx > 0) {
        idx--;
        cmdbuf[idx] = 0;
        if (isEchoOn) {
          Serial.print("\b \b"); // torna indietro, cancella, torna indietro
        }
      }
    }
  }

  cmdbuf[idx] = '\0';  // chiusura stringa
  Serial.println();
}

void serialLoop() {
  if (isWriting) {
    readCommand();

    // Fine scrittura
    if (strcmp(cmdbuf, "") == 0) {
      isWriting = false;

      if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));

      if (memFromArduino) {
        if (clockwasEnabled) startClock();
      } else {
        //if (clockwasEnabled) startClock();
        manageClockInterrupt();

        setAddCtrlBusOutput(false);

        releaseBus();
        busGranted = false;
      }
    } else {
      byte data_wr = strtol(cmdbuf, NULL, 16);

      if (memFromArduino) write_mem(current_add++, data_wr); else writeRAM(current_add++, data_wr);
    }
  } else if (isWritingBinary) {
    /*if (Serial.available()) {
      char c = Serial.read();

      if (memFromArduino) write_mem(current_add++, c); else writeRAM(current_add++, c);

      if (isComputerConnected && current_add % 60 == 0) {
        Serial.println(F("!STATUS5;"));
      }
      if (!isComputerConnected && current_add % 200 == 0) {
        Serial.print(F("."));
      }

      // Fine scrittura
      if (current_add == final_add) { 
        isWritingBinary = false;

        if (isComputerConnected) {
          Serial.println(F("!STATUS4;")); 
        } else {
          Serial.println(F(""));
          Serial.println(F("OK"));
        }

        if (!memFromArduino) {
          setAddCtrlBusOutput(false);

          releaseBus();
          busGranted = false;
        }
      }
    }*/
  } else if (isWritingBinaryFast) {
    /*if (Serial.available()) {
      char c = Serial.read();
      Serial.print("linelen: ");
      Serial.print(linelen);
      Serial.print(" char: ");
      Serial.print(c);
      Serial.print("  buffer finora: ");
      cmdbuf[linelen] = '\0';
      Serial.println(cmdbuf);

      if (c == '\n' || c == '\r') {
        if (linelen > 0) {
          //linebuf[linelen] = '\0';
          cmdbuf[linelen] = '\0';
          //Serial.print("!ERROR:");
          //Serial.print("Ricevuto: ");
          //Serial.print(linebuf);
          //Serial.print(";");
          //processFastWriteBase64(linebuf);
          processFastWriteBase64(cmdbuf);
          linelen = 0;
        }
      //} else if (linelen < LINEBUF_SIZE - 1) {
      } else if (linelen < COMMANDSIZE - 1) {
        //linebuf[linelen++] = c;
        cmdbuf[linelen++] = c;
      }
    }*/
  } else {
    readCommand();

    byte index = 0;
    char *strings[6];
    char *ptr = NULL;
    ptr = strtok(cmdbuf, " ");
    while (ptr != NULL) {
      strings[index++] = ptr;
      ptr = strtok(NULL, " ");
    }

    if (index > 0) {
      if (strcmp(strings[0], CMD_READ) == 0) {
        word startAdd = 0;
        word len = 16;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) read_mem(startAdd, len); else read_mem_ext(startAdd, len);
        }
      } else if (strcmp(strings[0], CMD_READ_BIN) == 0) {
        unsigned int startAdd = 0;
        unsigned int len = 16;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) read_mem_binary(startAdd, len); else read_mem_binary_ext(startAdd, len);
        }
      } else if (strcmp(strings[0], CMD_WRITE) == 0) {
        unsigned int startAdd = 0;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        current_add = startAdd;

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO WRITE EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO WRITE EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) {
            clockwasEnabled = clockEnabled;
            if (clockwasEnabled) stopClock();

            isWriting = true;
          } else {
            removeClockInterrupt();

            Serial.println(F("Richiede bus"));
            busGranted = requestBus();
            if (busGranted) {
              Serial.println(F("Bus ottenuto"));
              setAddCtrlBusOutput(true);

              // Il trigger sul clock disturba la lettura seriale e quindi ferma il clock
              // Va fatto dopo aver ottenuto il bus altrimenti lo Z80 non effettua la
              // lettura della richiesta di bus
              //clockwasEnabled = clockEnabled;
              //if (clockwasEnabled) stopClock();
              

              isWriting = true;

              //manageClockInterrupt();
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT WRITE;")); else Serial.println(F("BUS NOT GRANTED, CANNOT WRITE"));
            }
          }
        }
      } else if (strcmp(strings[0], CMD_WRITE_BIN) == 0) {
        unsigned int startAdd = 0;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        current_add = startAdd;
        
        if (memFromArduino) {
          //if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));
          if (!isComputerConnected) Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));

          if (xmodem.receive()) {
            delay(100);
            if (!isComputerConnected) {
              //Serial.println(F("!STATUS4;")); 
           // } else {
              Serial.println(F("OK"));
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:AN ERROR OCCURRED DURING FILE TRANSFER;")); else Serial.println(F("AN ERROR OCCURRED DURING FILE TRANSFER"));
          }
        } else {
          busGranted = requestBus();
          if (busGranted) {
            setAddCtrlBusOutput(true);

            bool ret = xmodem.receive();
            delay(100);
            if (ret) {
              if (isComputerConnected) {
                Serial.println(F("!STATUS4;")); 
              } else {
                Serial.println(F("OK"));
              }
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:AN ERROR OCCURRED DURING FILE TRANSFER;")); else Serial.println(F("AN ERROR OCCURRED DURING FILE TRANSFER"));
            }

            setAddCtrlBusOutput(false);

            releaseBus();
            busGranted = false;

            if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
          }
        }
        /*unsigned int startAdd = 0;
        unsigned int len = -1;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);
        current_add = startAdd;
        final_add = startAdd + len;

        if (len == -1) {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING LEN;")); else Serial.println(F("MISSING LEN"));
        } else {
          if (memFromArduino) {
            isWritingBinary = true;
          } else {
            busGranted = requestBus();
            if (busGranted) {
              setAddCtrlBusOutput(true);

              isWritingBinary = true;

              if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE"));
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
            }
          }
        }*/
      } /*else if (strcmp(strings[0], CMD_WRITE_BIN_FAST) == 0) {
        unsigned int startAdd = 0;
        unsigned int len = -1;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);
        startWriteAddress = startAdd;
        writeAddress = startAdd;
        bytesRemaining = len;

        if (len == -1) {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING LEN;")); else Serial.println(F("MISSING LEN"));
        } else {
          if (memFromArduino) {
            isWritingBinaryFast = true;
          } else {
            Serial.println(F("request bus"));
            busGranted = requestBus();
            if (busGranted) {
              setAddCtrlBusOutput(true);
              Serial.println(F("bus granted"));

              isWritingBinaryFast = true;

              if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND BASE64 STRING"));
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
            }
          }
        }
      } */ else if (strcmp(strings[0], CMD_SET_ECHO) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            isEchoOn = true;
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            isEchoOn = false;
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_SET_COMPUTER_CONNECTED) == 0) {
        isEchoOn = false;
        isComputerConnected = true;
      } else if (strcmp(strings[0], CMD_SET_HUMAN_CONNECTED) == 0) {
        isEchoOn = true;
        isComputerConnected = false;
      } else if (strcmp(strings[0], CMD_SET_CLOCK_FREQ) == 0) {  
        if (index == 2) {
          char* endPtr;
          unsigned int freq_val = (unsigned int)strtoul(strings[1], &endPtr, 10);  // base 10
          bool clockwasEnabled = clockEnabled;
          if (clockwasEnabled) stopClock();
          setClockFrequency(freq_val);
          if (clockwasEnabled) startClock();
          if (isComputerConnected) Serial.println(F("!OK;")); else {
            Serial.print(F("OK frequency set to "));
            Serial.print(freq);
            Serial.println(F(" Hz"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_CLOCK) == 0) { 
        if (index == 2) {
          if (strcmp(strings[1], "start") == 0) {
            if (clockFromArduino) {
              startClock();
              if (isComputerConnected) Serial.println("!OK;"); else Serial.println("OK");
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOK EXTERNAL;")); else Serial.println(F("CLOCK IS SET TO EXTERNAL"));
            }
          } else if (strcmp(strings[1], "stop") == 0) {
            if (clockFromArduino) {
              stopClock();
              if (isComputerConnected) Serial.println("!OK;"); else Serial.println("OK");
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOK EXTERNAL;")); else Serial.println(F("CLOCK IS SET TO EXTERNAL"));
            }
          } else if (strcmp(strings[1], "arduino") == 0) {
            setClockFromArduino();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "external") == 0) {
            setClockExternal();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_LOG) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            enableLog();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            disableLog();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_DEBUG) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            debug_mode = true;
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            debug_mode = false;
            in_wait = false;
            first_wait_logged = false;
            setWAIT(false);
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_STEP) == 0) {
        in_wait = false;
        first_wait_logged = false;
        //setDemux(DEMUX_ST_EXIT_WAIT);
        //digitalWrite(Z80_WAIT, HIGH);
        setWAIT(false);
      } else if (strcmp(strings[0], CMD_RESET) == 0) {
        bool clockwasEnabled = clockEnabled;
        if (clockFromArduino) {
          if (clockwasEnabled) stopClock();
        }
        doReset();
        if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
        if (clockFromArduino && clockwasEnabled) startClock();
      } else if (strcmp(strings[0], CMD_DUMP) == 0) {
        if (memFromArduino) {
          if (debug_mode) {
            if (!clockFromArduino || clockEnabled) {
              if (inject_mode) {
                if (isComputerConnected) Serial.println(F("!ERROR:ALREADY DUMPING;")); else Serial.println(F("DUMP ALREADY IN PROGRESS"));
              } else {
                word pc = z80_add;  // PC visibile durante M1
                //Serial.print("Iniezione dump registri da PC = 0x");
                //Serial.println(pc, HEX);
                inject_address = pc;
                prepareInjectCode(pc);
                setWAIT(false);  // rilascia WAIT esegue il codice iniettato
              }
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOCK FROM ARDUINO BUT NOT ACTIVE;")); else Serial.println(F("THE CLCK IS PROVIDED BY ARDUINO BUT IT IS OFF"));
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:DEBUG NON ACTIVE;")); else Serial.println(F("DEBUG MODE SHOULD BE ACTIVE FOR REGISTERS DUMP"));
          }
        } else {
          if (monitorEnabled) {
            if (debug_mode) {
              // Devo fare uno step rilasciando il WAIT altrimenti non viene sentito l'interrupt
              in_wait = false;
              first_wait_logged = false;
              dumpRequested = true;
              dumpRunning = false;
              intRequested = false;
              setWAIT(false);
            } else {
              endMonitorDetected = false;
              busRequested = false;
              interruptCycleDetected = false;
              interruptOutput(true);
              interruptWrite(false);
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:MONITOR NON ACTIVE;")); else Serial.println(F("MONITOR SHOULD BE ACTIVE FOR REGISTERS DUMP"));
          }        
        }
      } else if (strcmp(strings[0], CMD_MEM_SEL) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "arduino") == 0) {
            setMemFromArduino();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "external") == 0) {
            setMemExternal();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_GET_INFO) == 0) {
        if (isComputerConnected) {
          Serial.print(F("!INFO:"));
          if (clockFromArduino) {
            Serial.print(F("CARD:ALEX80\xC2\xB5,SCLK:A,FCLK:"));
            Serial.print(freq);
            if (clockEnabled) Serial.print(F(",ECLK:1,")); else Serial.print(F(",ECLK:0,"));
          } else {
            Serial.print(F("SCLK:E,"));
          }
          if (memFromArduino) Serial.print(F("SMEM:A,")); else Serial.print(F("SMEM:E,"));
          if (debug_mode) Serial.print(F("DEBUG:ON,")); else Serial.print(F("DEBUG:OFF,"));
          if (monitorEnabled) Serial.print(F("MONITOR:ON")); else Serial.print(F("MONITOR:OFF"));
          Serial.println(";");
        } else {
          Serial.println(F("Settings"));
          Serial.println(F("  Card: ALEX80µ"));
          if (clockFromArduino) {
            Serial.println(F("  Clock: Arduino"));
            Serial.print(F("  Clock freq: "));
            Serial.print(freq);
            Serial.println(F(" Hz"));
            if (clockEnabled) Serial.println(F("  Clock: On")); else Serial.println(F("  Clock: Off"));
          } else {
            Serial.println(F("  Clock: External"));
          }
          if (memFromArduino) Serial.println(F("  Memory: Arduino")); else Serial.println(F("  Memory: External"));
          if (debug_mode) Serial.println(F("  Debug: On")); else Serial.println(F("  Debug: Off"));
          if (monitorEnabled) Serial.println(F("  Monitor: On")); else Serial.println(F("  Monitor: Off"));
        }
      } else if (strcmp(strings[0], CMD_NMI) == 0) {
        digitalWrite(Z80_NMI, LOW);
        delay(500);
        digitalWrite(Z80_NMI, HIGH);
 
        if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
      } else if (strcmp(strings[0], CMD_MONITOR) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            if (clockFromArduino && !clockEnabled) {
              if (isComputerConnected) Serial.println(F("!ERROR:CLK FROM ARDUINO BUT NOT ACTIVE;")); else Serial.println(F("THE CLOCK IS FROM ARDUINO BUT NOT ACTIVE. PLEASE ACTIVATE CLOCK."));
            } else if (memFromArduino) {
              if (isComputerConnected) Serial.println(F("!ERROR:MEMORY FROM ARDUINO, MONITOR NOT NEEDED;")); else Serial.println(F("MEMORY FROM ARDUINO, MONITOR NOT NEEDED."));
            } else {
              setMonitorEnabled();

              // Carica il programma demo in memoria (Funziona se c'è il clock attivo altrimenti non riceve il bus grant)
              busGranted = requestBus();
              if (busGranted) {
                setAddCtrlBusOutput(true);
                if (clockFromArduino) stopClock();  
                for (int i=0; i<sizeof(demo_prog_ext); ++i) writeRAM(0x8000+i, pgm_read_byte(&demo_prog_ext[i]));
                for (int i=0; i<sizeof(monitor_prog); ++i) writeRAM(0xF010+i, pgm_read_byte(&monitor_prog[i]));
                writeRAM(0xF000, 0x10);
                writeRAM(0xF001, 0xF0);
                setAddCtrlBusOutput(false);
                releaseBus();
                busGranted = false;
                if (clockFromArduino) startClock();
              }
            
              if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
            }
          } else if (strcmp(strings[1], "off") == 0) {
            setMonitorDisabled();
            
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_HELP) == 0) {
        Serial.println(F("Usage:"));
        Serial.println(F(""));
        Serial.println(F("r start length                      read exadecimal"));
        Serial.println(F("rb start length                     read binary"));
        Serial.println(F("w start                             write exadecimal, new line to end"));
        Serial.println(F("wb start                            write binary"));
        Serial.println(F("sclk freq                           set clock frequency"));
        Serial.println(F("clk start/stop/arduino/external     start/stop/arduino/external clock"));
        Serial.println(F("mem arduino/external                arduino/external memory"));
        Serial.println(F("cc                                  set computer connected"));
        Serial.println(F("hc                                  set human conneted"));
        Serial.println(F("echo on/off                         set echo on/off"));
        Serial.println(F("log on/off                          set log on/off"));
        Serial.println(F("info                                get config infos"));
        Serial.println(F("debug on/off                        start/stop debug"));
        Serial.println(F("monitor on/off                      start/stop monitor"));
        Serial.println(F("?                                   this help"));
      } else {
        if (isComputerConnected) Serial.println(F("!ERROR:WRONG COMMAND;")); else Serial.println(F("WRONG COMMAND"));
      }
    } else {
      if (isComputerConnected) Serial.println(F("!ERROR:WRONG COMMAND;")); else Serial.println(F("WRONG COMMAND"));
    }
  }
}


// Con chiamate non bloccanti





// --- funzione per impostare la callback
void setCommandHandler(CommandHandler handler) {
  onCommand = handler;
}

// --- funzione da chiamare dentro loop()
void readCommandNonBlocking() {
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (cmdIndex > 0) { // comando non vuoto
        cmdbuf[cmdIndex] = '\0';
        if (onCommand) {
          onCommand(cmdbuf);   // chiama la callback
        }
        cmdIndex = 0;
      }
    } else {
      if (cmdIndex < COMMANDSIZE - 1) {
        cmdbuf[cmdIndex++] = c;
      }
    }
  }
}

void myCommandHandler(const char* cmd) {
  if (isWriting) {
    // Fine scrittura
    if (strcmp(cmdbuf, "end") == 0) {
      isWriting = false;

      if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));

      if (memFromArduino) {
        if (clockwasEnabled) startClock();
      } else {
        //if (clockwasEnabled) startClock();
        manageClockInterrupt();

        setAddCtrlBusOutput(false);

        releaseBus();
        busGranted = false;
      }
    } else {
      byte data_wr = strtol(cmdbuf, NULL, 16);

      if (memFromArduino) write_mem(current_add++, data_wr); else writeRAM(current_add++, data_wr);
    }
  } else {
    byte index = 0;
    char *strings[6];
    char *ptr = NULL;
    ptr = strtok(cmdbuf, " ");
    while (ptr != NULL) {
      strings[index++] = ptr;
      ptr = strtok(NULL, " ");
    }

    if (index > 0) {
      if (strcmp(strings[0], CMD_READ) == 0) {
        word startAdd = 0;
        word len = 16;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) read_mem(startAdd, len); else read_mem_ext(startAdd, len);
        }
      } else if (strcmp(strings[0], CMD_READ_BIN) == 0) {
        unsigned int startAdd = 0;
        unsigned int len = 16;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO READ EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) read_mem_binary(startAdd, len); else read_mem_binary_ext(startAdd, len);
        }
      } else if (strcmp(strings[0], CMD_WRITE) == 0) {
        unsigned int startAdd = 0;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        current_add = startAdd;

        if (clockFromArduino && !memFromArduino && !clockEnabled) {
          if (isComputerConnected) Serial.println(F("!ERROR:ARDUINO CLOCK SHOULD BE ENABLED TO WRITE EXTERNAL MEMORY;")); else Serial.println(F("ARDUINO CLOCK SHOULD BE ENABLED TO WRITE EXTERNAL MEMORY"));
        } else {
          if (memFromArduino) {
            clockwasEnabled = clockEnabled;
            if (clockwasEnabled) stopClock();

            isWriting = true;
          } else {
            removeClockInterrupt();

            Serial.println(F("Richiede bus"));
            busGranted = requestBus();
            if (busGranted) {
              Serial.println(F("Bus ottenuto"));
              setAddCtrlBusOutput(true);

              // Il trigger sul clock disturba la lettura seriale e quindi ferma il clock
              // Va fatto dopo aver ottenuto il bus altrimenti lo Z80 non effettua la
              // lettura della richiesta di bus
              //clockwasEnabled = clockEnabled;
              //if (clockwasEnabled) stopClock();
              

              isWriting = true;

              //manageClockInterrupt();
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT WRITE;")); else Serial.println(F("BUS NOT GRANTED, CANNOT WRITE"));
            }
          }
        }
      } else if (strcmp(strings[0], CMD_WRITE_BIN) == 0) {
        unsigned int startAdd = 0;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        current_add = startAdd;
        
        if (memFromArduino) {
          //if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));
          if (!isComputerConnected) Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));

          if (xmodem.receive()) {
            delay(100);
            if (!isComputerConnected) {
              //Serial.println(F("!STATUS4;")); 
           // } else {
              Serial.println(F("OK"));
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:AN ERROR OCCURRED DURING FILE TRANSFER;")); else Serial.println(F("AN ERROR OCCURRED DURING FILE TRANSFER"));
          }
        } else {
          busGranted = requestBus();
          if (busGranted) {
            setAddCtrlBusOutput(true);

            bool ret = xmodem.receive();
            delay(100);
            if (ret) {
              if (isComputerConnected) {
                Serial.println(F("!STATUS4;")); 
              } else {
                Serial.println(F("OK"));
              }
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:AN ERROR OCCURRED DURING FILE TRANSFER;")); else Serial.println(F("AN ERROR OCCURRED DURING FILE TRANSFER"));
            }

            setAddCtrlBusOutput(false);

            releaseBus();
            busGranted = false;

            if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE (XMODEM PROTOCOL)"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
          }
        }
        /*unsigned int startAdd = 0;
        unsigned int len = -1;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);
        current_add = startAdd;
        final_add = startAdd + len;

        if (len == -1) {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING LEN;")); else Serial.println(F("MISSING LEN"));
        } else {
          if (memFromArduino) {
            isWritingBinary = true;
          } else {
            busGranted = requestBus();
            if (busGranted) {
              setAddCtrlBusOutput(true);

              isWritingBinary = true;

              if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND FILE"));
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
            }
          }
        }*/
      } /*else if (strcmp(strings[0], CMD_WRITE_BIN_FAST) == 0) {
        unsigned int startAdd = 0;
        unsigned int len = -1;
        if (index > 1) startAdd = strtol(strings[1], NULL, 16);
        if (index > 2) len = strtol(strings[2], NULL, 10);
        startWriteAddress = startAdd;
        writeAddress = startAdd;
        bytesRemaining = len;

        if (len == -1) {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING LEN;")); else Serial.println(F("MISSING LEN"));
        } else {
          if (memFromArduino) {
            isWritingBinaryFast = true;
          } else {
            Serial.println(F("request bus"));
            busGranted = requestBus();
            if (busGranted) {
              setAddCtrlBusOutput(true);
              Serial.println(F("bus granted"));

              isWritingBinaryFast = true;

              if (isComputerConnected) Serial.println(F("!STATUS3;")); else Serial.println(F("SEND BASE64 STRING"));
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:BUS NOT GRANTED, CANNOT READ;")); else Serial.println(F("BUS NOT GRANTED, CANNOT READ"));
            }
          }
        }
      } */ else if (strcmp(strings[0], CMD_SET_ECHO) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            isEchoOn = true;
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            isEchoOn = false;
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_SET_COMPUTER_CONNECTED) == 0) {
        isEchoOn = false;
        isComputerConnected = true;
      } else if (strcmp(strings[0], CMD_SET_HUMAN_CONNECTED) == 0) {
        isEchoOn = true;
        isComputerConnected = false;
      } else if (strcmp(strings[0], CMD_SET_CLOCK_FREQ) == 0) {  
        if (index == 2) {
          char* endPtr;
          unsigned int freq_val = (unsigned int)strtoul(strings[1], &endPtr, 10);  // base 10
          bool clockwasEnabled = clockEnabled;
          if (clockwasEnabled) stopClock();
          setClockFrequency(freq_val);
          if (clockwasEnabled) startClock();
          if (isComputerConnected) Serial.println(F("!OK;")); else {
            Serial.print(F("OK frequency set to "));
            Serial.print(freq);
            Serial.println(F(" Hz"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_CLOCK) == 0) { 
        if (index == 2) {
          if (strcmp(strings[1], "start") == 0) {
            if (clockFromArduino) {
              startClock();
              if (isComputerConnected) Serial.println("!OK;"); else Serial.println("OK");
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOK EXTERNAL;")); else Serial.println(F("CLOCK IS SET TO EXTERNAL"));
            }
          } else if (strcmp(strings[1], "stop") == 0) {
            if (clockFromArduino) {
              stopClock();
              if (isComputerConnected) Serial.println("!OK;"); else Serial.println("OK");
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOK EXTERNAL;")); else Serial.println(F("CLOCK IS SET TO EXTERNAL"));
            }
          } else if (strcmp(strings[1], "arduino") == 0) {
            setClockFromArduino();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "external") == 0) {
            setClockExternal();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_LOG) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            enableLog();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            disableLog();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_DEBUG) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            enableDebug();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "off") == 0) {
            disableDebug();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_STEP) == 0) {
        in_wait = false;
        first_wait_logged = false;
        //setDemux(DEMUX_ST_EXIT_WAIT);
        //digitalWrite(Z80_WAIT, HIGH);
        setWAIT(false);
      } else if (strcmp(strings[0], CMD_RESET) == 0) {
        bool clockwasEnabled = clockEnabled;
        if (clockFromArduino) {
          if (clockwasEnabled) stopClock();
        }
        doReset();
        if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
        if (clockFromArduino && clockwasEnabled) startClock();
      } else if (strcmp(strings[0], CMD_DUMP) == 0) {
        if (memFromArduino) {
          if (debug_mode) {
            if (!clockFromArduino || clockEnabled) {
              if (inject_mode) {
                if (isComputerConnected) Serial.println(F("!ERROR:ALREADY DUMPING;")); else Serial.println(F("DUMP ALREADY IN PROGRESS"));
              } else {
                word pc = z80_add;  // PC visibile durante M1
                //Serial.print("Iniezione dump registri da PC = 0x");
                //Serial.println(pc, HEX);
                inject_address = pc;
                prepareInjectCode(pc);
                setWAIT(false);  // rilascia WAIT esegue il codice iniettato
              }
            } else {
              if (isComputerConnected) Serial.println(F("!ERROR:CLOCK FROM ARDUINO BUT NOT ACTIVE;")); else Serial.println(F("THE CLCK IS PROVIDED BY ARDUINO BUT IT IS OFF"));
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:DEBUG NON ACTIVE;")); else Serial.println(F("DEBUG MODE SHOULD BE ACTIVE FOR REGISTERS DUMP"));
          }
        } else {
          if (monitorEnabled) {
            if (debug_mode) {
              // Devo fare uno step rilasciando il WAIT altrimenti non viene sentito l'interrupt
              in_wait = false;
              first_wait_logged = false;
              dumpRequested = true;
              dumpRunning = false;
              intRequested = false;
              setWAIT(false);
            } else {
              endMonitorDetected = false;
              busRequested = false;
              interruptCycleDetected = false;
              interruptOutput(true);
              interruptWrite(false);
            }
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:MONITOR NON ACTIVE;")); else Serial.println(F("MONITOR SHOULD BE ACTIVE FOR REGISTERS DUMP"));
          }        
        }
      } else if (strcmp(strings[0], CMD_MEM_SEL) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "arduino") == 0) {
            setMemFromArduino();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else if (strcmp(strings[1], "external") == 0) {
            setMemExternal();
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_GET_INFO) == 0) {
        if (isComputerConnected) {
          Serial.print(F("!INFO:"));
          if (clockFromArduino) {
            Serial.print(F("CARD:ALEX80\xC2\xB5,SCLK:A,FCLK:"));
            Serial.print(freq);
            if (clockEnabled) Serial.print(F(",ECLK:1,")); else Serial.print(F(",ECLK:0,"));
          } else {
            Serial.print(F("SCLK:E,"));
          }
          if (memFromArduino) Serial.print(F("SMEM:A,")); else Serial.print(F("SMEM:E,"));
          if (debug_mode) Serial.print(F("DEBUG:ON,")); else Serial.print(F("DEBUG:OFF,"));
          if (monitorEnabled) Serial.print(F("MONITOR:ON")); else Serial.print(F("MONITOR:OFF"));
          Serial.println(";");
        } else {
          Serial.println(F("Settings"));
          Serial.println(F("  Card: ALEX80µ"));
          if (clockFromArduino) {
            Serial.println(F("  Clock: Arduino"));
            Serial.print(F("  Clock freq: "));
            Serial.print(freq);
            Serial.println(F(" Hz"));
            if (clockEnabled) Serial.println(F("  Clock: On")); else Serial.println(F("  Clock: Off"));
          } else {
            Serial.println(F("  Clock: External"));
          }
          if (memFromArduino) Serial.println(F("  Memory: Arduino")); else Serial.println(F("  Memory: External"));
          if (debug_mode) Serial.println(F("  Debug: On")); else Serial.println(F("  Debug: Off"));
          if (monitorEnabled) Serial.println(F("  Monitor: On")); else Serial.println(F("  Monitor: Off"));
        }
      } else if (strcmp(strings[0], CMD_NMI) == 0) {
        digitalWrite(Z80_NMI, LOW);
        delay(50);
        digitalWrite(Z80_NMI, HIGH);
 
        if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
      } else if (strcmp(strings[0], CMD_MONITOR) == 0) {
        if (index == 2) {
          if (strcmp(strings[1], "on") == 0) {
            if (clockFromArduino && !clockEnabled) {
              if (isComputerConnected) Serial.println(F("!ERROR:CLK FROM ARDUINO BUT NOT ACTIVE;")); else Serial.println(F("THE CLOCK IS FROM ARDUINO BUT NOT ACTIVE. PLEASE ACTIVATE CLOCK."));
            } else if (memFromArduino) {
              if (isComputerConnected) Serial.println(F("!ERROR:MEMORY FROM ARDUINO, MONITOR NOT NEEDED;")); else Serial.println(F("MEMORY FROM ARDUINO, MONITOR NOT NEEDED."));
            } else {
              setMonitorEnabled();

              // Carica il programma demo in memoria (Funziona se c'è il clock attivo altrimenti non riceve il bus grant)
              busGranted = requestBus();
              if (busGranted) {
                setAddCtrlBusOutput(true);
                if (clockFromArduino) stopClock();  
                for (int i=0; i<sizeof(demo_prog_ext); ++i) writeRAM(0x8000+i, pgm_read_byte(&demo_prog_ext[i]));
                for (int i=0; i<sizeof(monitor_prog); ++i) writeRAM(0xF010+i, pgm_read_byte(&monitor_prog[i]));
                writeRAM(0xF000, 0x10);
                writeRAM(0xF001, 0xF0);
                setAddCtrlBusOutput(false);
                releaseBus();
                busGranted = false;
                if (clockFromArduino) startClock();
              }
            
              if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
            }
          } else if (strcmp(strings[1], "off") == 0) {
            setMonitorDisabled();
            
            if (isComputerConnected) Serial.println(F("!OK;")); else Serial.println(F("OK"));
          } else {
            if (isComputerConnected) Serial.println(F("!ERROR:WRONG PARAMETER;")); else Serial.println(F("WRONG PARAMETER"));
          }
        } else {
          if (isComputerConnected) Serial.println(F("!ERROR:MISSING PARAMETERS;")); else Serial.println(F("MISSING PARAMETERS"));
        }
      } else if (strcmp(strings[0], CMD_HELP) == 0) {
        Serial.println(F("Usage:"));
        Serial.println(F(""));
        Serial.println(F("r start length                      read exadecimal"));
        Serial.println(F("rb start length                     read binary"));
        Serial.println(F("w start                             write exadecimal, new line to end"));
        Serial.println(F("wb start                            write binary"));
        Serial.println(F("sclk freq                           set clock frequency"));
        Serial.println(F("clk start/stop/arduino/external     start/stop/arduino/external clock"));
        Serial.println(F("mem arduino/external                arduino/external memory"));
        Serial.println(F("cc                                  set computer connected"));
        Serial.println(F("hc                                  set human conneted"));
        Serial.println(F("echo on/off                         set echo on/off"));
        Serial.println(F("log on/off                          set log on/off"));
        Serial.println(F("info                                get config infos"));
        Serial.println(F("debug on/off                        start/stop debug"));
        Serial.println(F("monitor on/off                      start/stop monitor"));
        Serial.println(F("?                                   this help"));
      } else {
        if (isComputerConnected) Serial.println(F("!ERROR:WRONG COMMAND;")); else Serial.println(F("WRONG COMMAND"));
      }
    } else {
      if (isComputerConnected) Serial.println(F("!ERROR:WRONG COMMAND;")); else Serial.println(F("WRONG COMMAND"));
    }
  }
}