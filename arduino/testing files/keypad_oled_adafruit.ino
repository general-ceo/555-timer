#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_Keypad.h"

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

// ---------- Input buffer ----------
const byte MAX_DIGITS = 4;    // 4-digit code
char entry[MAX_DIGITS + 1] = "";
byte entryLen = 0;

void drawScreen() {
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Enter code:");

  display.setTextSize(3);
  display.setCursor(0, 24);
  display.print(entry);
  if (entryLen < MAX_DIGITS) display.print('_');   // cursor

  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("* back   # clear");

  display.display();
}

void setup() {
  Serial.begin(9600);
  keypad.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED not found - check wiring and address");
    while (true);   // stop here
  }

  drawScreen();
}

void loop() {
  keypad.tick();

  while (keypad.available()) {
    keypadEvent e = keypad.read();
    if (e.bit.EVENT != KEY_JUST_PRESSED) continue;

    char key = (char)e.bit.KEY;
    Serial.println(key);

    if (key >= '0' && key <= '9') {
      if (entryLen < MAX_DIGITS) {
        entry[entryLen++] = key;
        entry[entryLen] = '\0';
      }
    } else if (key == '*') {          // backspace
      if (entryLen > 0) {
        entry[--entryLen] = '\0';
      }
    } else if (key == '#') {          // clear all
      entryLen = 0;
      entry[0] = '\0';
    }

    drawScreen();
  }
}
