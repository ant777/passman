#pragma once
#include <Arduino.h>
#include "ext_rtc.h"
#include "RTClib.h"
#include <Wire.h>

class ExtRTCClass {
  private:
    ExtRTCClass() = default;

  public:
    ExtRTCClass(const ExtRTCClass&) = delete;
    ExtRTCClass& operator=(const ExtRTCClass&) = delete;

    static    ExtRTCClass& getInstance();
    String    init(String cachedTs);
    String    time();
    DateTime  now();
    void      syncTime(String cachedTs);
    String    ntp();

};

// Expose a clean global alias
extern ExtRTCClass& ExtRTC;
