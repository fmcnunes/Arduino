#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

static unsigned long lastDisplay = 0;

void loopLcd() {
  const unsigned long now = millis();
  if (now - lastDisplay > 1000) {
    lastDisplay = now;
    showDisplay();
  }
}

void showDisplay() {
  /*
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(10, 20);
  display.print(" ");
  display.print(" s");
  display.display();
  */
}
