#include "Led.h"
#include "Type.h"
#include <FastLED.h>
#include "pin_config.h"

int ledMode = 0; // 0 - off ; 1 - on; 2 - constant blink ;
int prevTickLedMode = 0;
int prevLedMode = 0;
bool blinkingState = false;
CRGB leds[1];
CRGB colors[5] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Black, CRGB::Cyan};

LedClass& LedClass::getInstance() {
  static LedClass instance;
  return instance;
}

void LedClass::tick() {
  if (ledMode == 0) {
    if (prevTickLedMode != 0) {
      prevTickLedMode = 0;
      FastLED.setBrightness(0);
      FastLED.show();
    }
    return;
  }
  if (ledMode == 1) {
    if (prevTickLedMode != 1) {
      prevTickLedMode = 1;
      FastLED.setBrightness(20);
      FastLED.show();
    }
    return;
  }
  if (ledMode == 0) {
    if (prevTickLedMode != 0) {
      prevTickLedMode = 0;
      FastLED.setBrightness(0);
      FastLED.show();
    }
    return;
  }
//  if (isBTKeyboardModeActive && !bleKeyboard.isConnected() || !isBTKeyboardModeActive && !isConnected()) {
  if (ledMode == 2) {
    if (int(floor(millis() / 500)) % 2 == 0) {
      FastLED.setBrightness(0);
      FastLED.show();
    } else {
      FastLED.setBrightness(100);
      FastLED.show();
    }
  } else {
    FastLED.setBrightness(100);
    FastLED.show();
  }
}

void LedClass::setBlinking() {
  prevLedMode = ledMode;
  ledMode = 2;
}
void LedClass::setOn() {
  prevLedMode = ledMode;
  ledMode = 1;
}
void LedClass::setModeDefault() {
  ledMode = 0;
}
void LedClass::setOff() {
  ledMode = 0;
  FastLED.clear(true);
}
void LedClass::setModePrev() {
  ledMode = prevLedMode;
  prevLedMode = 0;
}
void LedClass::setRed() {
  leds[0] = colors[0];
}
void LedClass::setBlue() {
  leds[0] = colors[2];
}

void LedClass::setCyan() {
  leds[0] = colors[4];
}

void LedClass::init() {
  FastLED.addLeds<APA102, LED_DI_PIN, LED_CI_PIN, BGR>(leds, 1);  // BGR ordering is typical
  FastLED.setBrightness(100);
  leds[0] = colors[2];
}

// Bind the global alias to the singleton instance
LedClass& LED = LedClass::getInstance();
