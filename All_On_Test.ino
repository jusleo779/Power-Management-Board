/*
  All-On Test - Power Management Board display
  Turns every segment and every digit ON and leaves them on.
  Expected: a steady 8.8.8. (all bars and dots lit).
  Power from USB only. Upload PowerBoard_Display.ino again when finished.
*/
void setup() {
  // D2..D9 = segments A..G and the dot, D10..D12 = the three digit transistors
  for (uint8_t pin = 2; pin <= 12; pin++) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
}

void loop() {
  // Nothing to do: everything stays on
}
