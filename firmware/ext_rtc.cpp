
#include "ext_rtc.h"
#include "RTClib.h"
#include <Wire.h>
#include "Type.h"
#include "pin_config.h"
#include <chrono>
#include <format>


RTC_DS3231 rtc;
ExtRTCClass& ExtRTCClass::getInstance() {
  static ExtRTCClass instance;
  return instance;
}

String ExtRTCClass::init(String cachedTs) {
  Wire.begin(QWIIC_I2C_SDA, QWIIC_I2C_SCL);

  if (!rtc.begin(&Wire)) {
//    Keyboard.print("Error");
    while (1) delay(10);
  }


    long long js_timestamp_ms = strtoll(cachedTs.c_str(), nullptr, 10);;
    auto tp = std::chrono::sys_time<std::chrono::milliseconds>{
        std::chrono::milliseconds{js_timestamp_ms}
    };
    
  if (rtc.lostPower()) {
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
        tp.time_since_epoch()
    ).count();

    rtc.adjust(DateTime(static_cast<uint32_t>(seconds)));
  }

    return std::format("{:%Y-%m-%dT%H:%M:%SZ}", tp).c_str();
}

DateTime ExtRTCClass::now() {
  return rtc.now();
}

// Bind the global alias to the singleton instance
ExtRTCClass& ExtRTC = ExtRTCClass::getInstance();
