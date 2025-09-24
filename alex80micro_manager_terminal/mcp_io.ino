


// MCP1
// GPA0 - A0
// GPA1 - A1
// GPA2 - A2
// GPA3 - A3
// GPA4 - A4
// GPA5 - A5
// GPA6 - A6
// GPA7 - X   // Evitare di usarla come input https://microchip.my.site.com/s/article/GPA7---GPB7-Cannot-Be-Used-as-Inputs-In-MCP23017
// GPB0 - A7
// GPB1 - A8
// GPB2 - A9
// GPB3 - A10
// GPB4 - A11
// GPB5 - A12
// GPB6 - A13
// GPB7 - X   // Evitare di usarla come input https://microchip.my.site.com/s/article/GPA7---GPB7-Cannot-Be-Used-as-Inputs-In-MCP23017

// MCP2
// GPA0 - RST
// GPA1 - HALT
// GPA2 - RFSH
// GPA3 - M1
// GPA4 - IOREQ
// GPA5 - MREQ
// GPA6 - WR
// GPA7 - X   // Evitare di usarla come input https://microchip.my.site.com/s/article/GPA7---GPB7-Cannot-Be-Used-as-Inputs-In-MCP23017
// GPB0 - A14
// GPB1 - A15
// GPB2 - BUSREQ
// GPB3 - BUSACK
// GPB4 - RD
// GPB5 - X
// GPB6 - X
// GPB7 - X   // Evitare di usarla come input https://microchip.my.site.com/s/article/GPA7---GPB7-Cannot-Be-Used-as-Inputs-In-MCP23017

#define GPA7       7
#define GPB5      13
#define GPB6      14
#define GPB7      15

void init_mcp() {
  // Inizializza il primo MCP su CS 10
  if (!mcp1.begin_SPI(10)) {
    Serial.println("Errore inizializzazione MCP1");
    while (1);
  }

   //Inizializza il secondo MCP su CS 9
   if (!mcp2.begin_SPI(9)) {
    Serial.println("Errore inizializzazione MCP2");
    while (1);
  }

  mcp1.pinMode(MP1_A0, INPUT);
  mcp1.pinMode(MP1_A1, INPUT);
  mcp1.pinMode(MP1_A2, INPUT);
  mcp1.pinMode(MP1_A3, INPUT);
  mcp1.pinMode(MP1_A4, INPUT);
  mcp1.pinMode(MP1_A5, INPUT);
  mcp1.pinMode(MP1_A6, INPUT);
  mcp1.pinMode(GPA7, OUTPUT);
  mcp1.pinMode(MP1_A7, INPUT);
  mcp1.pinMode(MP1_A8, INPUT);
  mcp1.pinMode(MP1_A9, INPUT);
  mcp1.pinMode(MP1_A10, INPUT);
  mcp1.pinMode(MP1_A11, INPUT);
  mcp1.pinMode(MP1_A12, INPUT);
  mcp1.pinMode(MP1_A13, INPUT);
  mcp1.pinMode(GPB7, OUTPUT);

  mcp2.pinMode(MP2_RST, OUTPUT);
  mcp2.pinMode(MP2_HALT, INPUT);
  mcp2.pinMode(MP2_RFSH, INPUT);
  mcp2.pinMode(MP2_M1, INPUT);
  mcp2.pinMode(MP2_IOREQ, INPUT);
  mcp2.pinMode(MP2_MREQ, INPUT);
  mcp2.pinMode(MP2_WR, INPUT);
  mcp2.pinMode(GPA7, OUTPUT);
  mcp2.pinMode(MP2_A14, INPUT);
  mcp2.pinMode(MP2_A15, INPUT);
  mcp2.pinMode(MP2_BUSREQ, OUTPUT);
  mcp2.pinMode(MP2_BUSACK, INPUT);
  mcp2.pinMode(MP2_RD, INPUT);
  mcp2.pinMode(GPB5, OUTPUT);
  mcp2.pinMode(GPB6, OUTPUT);
  mcp2.pinMode(GPB7, OUTPUT);
}


inline void setBusreqHigh() {
  mcp2.digitalWrite(MP2_BUSREQ, HIGH);
}

inline void setBusreqLow() {
  mcp2.digitalWrite(MP2_BUSREQ, LOW);
}

inline void setResetHigh() {
  mcp2.digitalWrite(MP2_RST, HIGH);
}

inline void setResetLow() {
  mcp2.digitalWrite(MP2_RST, LOW);
}