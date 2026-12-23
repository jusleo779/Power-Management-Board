/*
  Power Management Board - Output voltage display (Rev A)
  Arduino Nano + 3-digit multiplexed 7-segment display

  Wiring (from the Power Management Board schematic):
    A0        <- ADC_SENSE  (VOUT through R3 = 43k top, R4 = 10k bottom)
    D2..D8    -> SEG_A..SEG_G  (through R5..R12, 300 ohm)
    D9        -> SEG_DP        (decimal point)
    D10..D12  -> DIG1..DIG3    (through R13..R15, 510 ohm, to the NPN transistor bases)

  Assumes a COMMON-CATHODE display: a segment lights when its pin is HIGH,
  and a digit turns on when its transistor base is HIGH.
  If your display is common-anode, tell Claude before uploading - the board
  would need different transistors, not just a code change.

  Display format: one decimal place, e.g. " 5.0" shows as "5.0", 12.5 shows as "12.5".
  The leading digit is blank below 10 V.

  CALIBRATION (do this once the board is powered the way it will normally run):
    1. Measure the Nano's 5V pin to GND with your meter. Put that number in VREF.
    2. Set VOUT to about 15 V. Read it with your meter.
    3. CAL = (meter reading) / (display reading). Put that in CAL, upload again.
    4. Check at 2, 5, 10, 15 and 20 V and record the error for your README.
*/

// ---------------- Pins ----------------
const uint8_t SEG_PINS[8] = {2, 3, 4, 5, 6, 7, 8, 9};  // A, B, C, D, E, F, G, DP
const uint8_t DIG_PINS[3] = {10, 11, 12};              // DIG1 (left), DIG2, DIG3 (right)
const uint8_t SENSE_PIN   = A0;

const uint8_t SEG_ON  = HIGH;  // common cathode: HIGH lights a segment
const uint8_t SEG_OFF = LOW;
const uint8_t DIG_ON  = HIGH;  // NPN transistor: HIGH on the base turns the digit on
const uint8_t DIG_OFF = LOW;

// ---------------- Measurement ----------------
const float R_TOP    = 43000.0;  // R3
const float R_BOTTOM = 10000.0;  // R4
const float VREF     = 5.00;     // step 1 of calibration: the Nano's measured 5V pin
const float CAL      = 1.000;    // step 3 of calibration: meter / display

const uint16_t SAMPLES      = 100;   // readings averaged per display update (about 0.2 s)
const uint16_t DIGIT_TIME_US = 2000; // how long each digit stays lit (3 digits -> about 167 Hz, no flicker)

// ---------------- Segment patterns ----------------
// bit 0 = A, bit 1 = B, ... bit 6 = G, bit 7 = DP
const uint8_t DIGIT_PATTERNS[10] = {
  0b00111111,  // 0
  0b00000110,  // 1
  0b01011011,  // 2
  0b01001111,  // 3
  0b01100110,  // 4
  0b01101101,  // 5
  0b01111101,  // 6
  0b00000111,  // 7
  0b01111111,  // 8
  0b01101111   // 9
};
const uint8_t PATTERN_BLANK = 0b00000000;
const uint8_t PATTERN_DASH  = 0b01000000;  // segment G only
const uint8_t DP_BIT        = 0b10000000;

// What each digit currently shows (left to right)
uint8_t frame[3] = {PATTERN_DASH, PATTERN_DASH, PATTERN_DASH};

// ---------------- State ----------------
unsigned long lastSwitchUs = 0;
uint8_t currentDigit = 0;
uint32_t sampleSum = 0;
uint16_t sampleCount = 0;

// ---------------- Display helpers ----------------
void allDigitsOff() {
  for (uint8_t i = 0; i < 3; i++) {
    digitalWrite(DIG_PINS[i], DIG_OFF);
  }
}

void setSegments(uint8_t pattern) {
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(SEG_PINS[i], (pattern & (1 << i)) ? SEG_ON : SEG_OFF);
  }
}

void showDigit(uint8_t digit) {
  allDigitsOff();               // turn everything off first, so the old digit doesn't "ghost"
  setSegments(frame[digit]);
  digitalWrite(DIG_PINS[digit], DIG_ON);
}

// Turns a voltage into what the 3 digits should show, with one decimal place
void updateFrame(float volts) {
  if (volts < 0.0) {
    volts = 0.0;
  }

  long tenths = (long)(volts * 10.0 + 0.5);  // e.g. 12.46 V -> 125

  if (tenths > 999) {                        // above 99.9 V: can't happen on this board
    frame[0] = PATTERN_DASH;
    frame[1] = PATTERN_DASH;
    frame[2] = PATTERN_DASH;
    return;
  }

  uint8_t tens  = tenths / 100;
  uint8_t ones  = (tenths / 10) % 10;
  uint8_t tenth = tenths % 10;

  frame[0] = (tens == 0) ? PATTERN_BLANK : DIGIT_PATTERNS[tens];  // blank leading zero
  frame[1] = DIGIT_PATTERNS[ones] | DP_BIT;                       // decimal point here
  frame[2] = DIGIT_PATTERNS[tenth];
}

// ---------------- Setup ----------------
void setup() {
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(SEG_PINS[i], OUTPUT);
    digitalWrite(SEG_PINS[i], SEG_OFF);
  }
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(DIG_PINS[i], OUTPUT);
    digitalWrite(DIG_PINS[i], DIG_OFF);
  }

  analogReference(DEFAULT);  // ADC measures against the Nano's 5V supply
  Serial.begin(115200);
  Serial.println(F("Power Management Board display - starting"));

  // Wiring check: show "8.8.8." (every segment lit) for 1.5 seconds.
  // If any segment stays dark, that segment's wiring or solder joint needs checking.
  frame[0] = DIGIT_PATTERNS[8] | DP_BIT;
  frame[1] = DIGIT_PATTERNS[8] | DP_BIT;
  frame[2] = DIGIT_PATTERNS[8] | DP_BIT;
  unsigned long start = millis();
  while (millis() - start < 1500) {
    for (uint8_t d = 0; d < 3; d++) {
      showDigit(d);
      delayMicroseconds(DIGIT_TIME_US);
    }
  }
  allDigitsOff();

  frame[0] = PATTERN_DASH;
  frame[1] = PATTERN_DASH;
  frame[2] = PATTERN_DASH;
  lastSwitchUs = micros();
}

// ---------------- Main loop ----------------
void loop() {
  unsigned long now = micros();
  if (now - lastSwitchUs < DIGIT_TIME_US) {
    return;
  }
  lastSwitchUs = now;

  // Move on to the next digit
  showDigit(currentDigit);
  currentDigit = (currentDigit + 1) % 3;

  // Take one reading per digit step, so the display never pauses
  sampleSum += analogRead(SENSE_PIN);
  sampleCount++;

  if (sampleCount >= SAMPLES) {
    float avgCounts = (float)sampleSum / sampleCount;
    float adcVolts  = avgCounts * VREF / 1024.0;
    float vout      = adcVolts * (R_TOP + R_BOTTOM) / R_BOTTOM * CAL;

    updateFrame(vout);

    // Also send it to the computer (Tools > Serial Monitor, 115200 baud) for calibration
    Serial.print(F("ADC avg: "));
    Serial.print(avgCounts, 1);
    Serial.print(F("   VOUT: "));
    Serial.print(vout, 2);
    Serial.println(F(" V"));

    sampleSum = 0;
    sampleCount = 0;
  }
}
