#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_Keypad.h"

// ---------- Settings ----------
const byte CODE_LEN = 4;                    // digits in the code
const unsigned long TIME_LIMIT_MS = 20000;  // 20 seconds, set to 0 for no time limit
const unsigned long RESULT_MS = 2000;       // how long the result message stays up

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64      // change to 32 if your OLED is 128x32
#define OLED_ADDRESS 0x3C     // try 0x3D if the screen stays blank
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- Keypad ----------
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
// Replace with the pins you found using the finder sketch, in order
byte rowPins[ROWS] = {2, 3, 4, 7};
byte colPins[COLS] = {9, 10, 11, 12};
Adafruit_Keypad keypad = Adafruit_Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ---------- State ----------
char secret[CODE_LEN + 1];   // the code shown on the OLED
char entry[CODE_LEN + 1];    // what the user has typed
byte entryLen = 0;
unsigned long startMs = 0;
int lastSecsLeft = -1;

// ---------- Display ----------
void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Header + countdown
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Enter this code:");
  if (TIME_LIMIT_MS > 0) {
    long left = (long)(TIME_LIMIT_MS - (millis() - startMs)) / 1000 + 1;
    if (left < 0) left = 0;
    if (left > (long)(TIME_LIMIT_MS / 1000)) left = TIME_LIMIT_MS / 1000;
    display.setCursor(104, 0);
    display.print(left);
    display.print("s");
  }

  // The code to type
  display.setTextSize(2);
  display.setCursor(0, 12);
  display.print(secret);

  // The user's input
  display.setTextSize(1);
  display.setCursor(0, 36);
  display.print("Your entry:");
  display.setTextSize(2);
  display.setCursor(0, 46);
  display.print(entry);
  if (entryLen < CODE_LEN) display.print('_');

  display.display();
}

void showResult(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 12);
  display.println(line1);
  display.setCursor(0, 36);
  display.println(line2);
  display.display();

  Serial.print(line1);
  Serial.print(" ");
  Serial.println(line2);
}

// ---------- Logic ----------
void newCode() {
  for (byte i = 0; i < CODE_LEN; i++) {
    secret[i] = '0' + random(10);
  }
  secret[CODE_LEN] = '\0';

  entryLen = 0;
  entry[0] = '\0';
  startMs = millis();
  lastSecsLeft = -1;

  // throw away any keys pressed during the result screen
  keypad.tick();
  while (keypad.available()) keypad.read();

  Serial.print("New code: ");
  Serial.println(secret);
  drawScreen();
}

void setup() {
  Serial.begin(9600);
  keypad.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED not found - check wiring and address");
    while (true);
  }

  // Not cryptographically secure, fine for a demo
  randomSeed(analogRead(A5) + micros());
  newCode();
}

void loop() {
  keypad.tick();

  while (keypad.available()) {
    keypadEvent e = keypad.read();
    if (e.bit.EVENT != KEY_JUST_PRESSED) continue;

    char key = (char)e.bit.KEY;

    if (key >= '0' && key <= '9') {
      if (entryLen < CODE_LEN) {
        entry[entryLen++] = key;
        entry[entryLen] = '\0';
      }
      drawScreen();
    } else if (key == '*') {            // backspace
      if (entryLen > 0) entry[--entryLen] = '\0';
      drawScreen();
    } else if (key == '#') {            // submit
      if (strcmp(entry, secret) == 0) {
        showResult("ACCESS", "GRANTED");
      } else {
        showResult("WRONG", "CODE");
      }
      delay(RESULT_MS);
      newCode();
      return;
    }
  }

  // Time limit
  if (TIME_LIMIT_MS > 0) {
    unsigned long elapsed = millis() - startMs;
    if (elapsed >= TIME_LIMIT_MS) {
      showResult("TIME", "UP");
      delay(RESULT_MS);
      newCode();
      return;
    }
    // refresh the countdown once per second
    int secsLeft = (TIME_LIMIT_MS - elapsed) / 1000;
    if (secsLeft != lastSecsLeft) {
      lastSecsLeft = secsLeft;
      drawScreen();
    }
  }
}
