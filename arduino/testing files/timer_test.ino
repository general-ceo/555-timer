/*
  555 timer test for the CLARUS wiring (ItsyBitsy M0 Express).
  Uses the same pins as the main sketch:
    A0 -> 555 pin 2 (trigger)
    A1 -> 555 pin 4 (reset)
    A2 <- 555 pin 3 (output, through the 1k / 2k divider)

  Open the Serial Monitor at 9600 baud. The test runs once at startup.
  Type t and press Enter to run it again.
*/

const int TRIG = A0;
const int RST  = A1;
const int OUT  = A2;

const int HIGH_LEVEL = 500;                     // about 1.6 V on a 3.3 V, 10-bit reading
const unsigned long GIVE_UP_NO_PULSE_MS = 3000; // stop early if the output never goes high
const unsigned long GIVE_UP_MS = 45000;         // stop if the window never ends

void runTest() {
  Serial.println();
  Serial.println(F("--- 555 timer test ---"));

  digitalWrite(TRIG, HIGH);                     // trigger idles HIGH
  digitalWrite(RST, LOW);                       // hold the 555 off, empty the capacitor
  delay(300);
  int idle = analogRead(OUT);
  Serial.print(F("Idle reading with reset held low: "));
  Serial.println(idle);
  if (idle > HIGH_LEVEL) {
    Serial.println(F("WARNING: output reads HIGH while reset is low."));
    Serial.println(F("  Check that 555 pin 4 goes to A1 and pin 1 is on ground."));
  }

  digitalWrite(RST, HIGH);                      // let the 555 run
  delay(50);
  Serial.println(F("Triggering..."));
  digitalWrite(TRIG, LOW);                      // short LOW pulse starts the window
  delay(5);
  digitalWrite(TRIG, HIGH);

  unsigned long t0 = millis();
  unsigned long lastHighAt = 0;
  unsigned long lastPrint = 0;
  bool seenHigh = false;
  int peak = 0;

  while (millis() - t0 < GIVE_UP_MS) {
    int v = analogRead(OUT);
    if (v > peak) peak = v;

    if (v > HIGH_LEVEL) {
      seenHigh = true;
      lastHighAt = millis();
    } else if (seenHigh && millis() - lastHighAt > 300) {
      break;                                    // output has stayed low: window is over
    } else if (!seenHigh && millis() - t0 > GIVE_UP_NO_PULSE_MS) {
      break;                                    // never went high
    }

    if (millis() - lastPrint >= 500) {
      lastPrint = millis();
      Serial.print((millis() - t0) / 1000.0, 1);
      Serial.print(F(" s   reading "));
      Serial.println(v);
    }
    delay(20);
  }

  digitalWrite(RST, LOW);                       // stop the timer

  Serial.println();
  Serial.print(F("Highest reading seen: "));
  Serial.println(peak);

  if (!seenHigh) {
    Serial.println(F("RESULT: FAIL - output never went high."));
    if (peak < 100) {
      Serial.println(F("  Reading stayed near 0: the 555 did not trigger, or pin 3 does not reach A2."));
      Serial.println(F("  Check 555 pin 8 = 5 V, pin 1 = ground, pins 6 and 7 tied together,"));
      Serial.println(F("  pin 2 on A0, pin 4 on A1, and the 1k from pin 3 to A2."));
    } else {
      Serial.println(F("  Signal is too weak. Make the 2k resistor to ground about 3k."));
    }
  } else if (millis() - t0 >= GIVE_UP_MS) {
    Serial.println(F("RESULT: output went high but never dropped."));
    Serial.println(F("  Check the timing capacitor polarity and that pins 6 and 7 are connected."));
  } else {
    float windowSec = (lastHighAt - t0) / 1000.0;
    Serial.print(F("Window length: "));
    Serial.print(windowSec, 1);
    Serial.println(F(" s (target about 20 s)"));
    if (peak < 600) {
      Serial.println(F("NOTE: peak is lowish. The signal works but the divider is marginal."));
    }
    if (windowSec >= 15.0 && windowSec <= 25.0) {
      Serial.println(F("RESULT: PASS - the 555 timer is working."));
    } else if (windowSec < 15.0) {
      Serial.println(F("RESULT: WORKS but the window is short. Use a larger resistor or capacitor."));
    } else {
      Serial.println(F("RESULT: WORKS but the window is long. Use a smaller resistor or capacitor."));
    }
  }

  Serial.println(F("Type t and press Enter to run again."));
}

void setup() {
  Serial.begin(9600);
  unsigned long start = millis();
  while (!Serial && millis() - start < 5000) {}  // wait for the Serial Monitor

  pinMode(TRIG, OUTPUT);
  pinMode(RST, OUTPUT);
  pinMode(OUT, INPUT);
  digitalWrite(TRIG, HIGH);
  digitalWrite(RST, LOW);

  runTest();
}

void loop() {
  if (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 't' || c == 'T') runTest();
  }
}
