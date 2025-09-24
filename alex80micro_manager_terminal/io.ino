inline void interruptOutput(bool isOutput) {
  pinMode(Z80_INT, isOutput?OUTPUT:INPUT);
}

inline void interruptWrite(bool val) {
  digitalWrite(Z80_INT, val);
}