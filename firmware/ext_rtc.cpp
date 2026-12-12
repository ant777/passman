
#include "ext_rtc.h"
#include "RTClib.h"
#include <Wire.h>
#include "Type.h"
#include "Config.h"
#include "pin_config.h"
#include <chrono>
#include <format>
#include <time.h>
#include <WiFi.h>


bool noRTCModule = false;
bool ntpRequested = false;
RTC_DS3231 rtc;
ExtRTCClass& ExtRTCClass::getInstance() {
  static ExtRTCClass instance;
  return instance;
}

void ExtRTCClass::syncTime(String cachedTs) {
  if (noRTCModule) {
    return;
  }
  long long js_timestamp_ms = strtoll(cachedTs.c_str(), nullptr, 10);;
  auto tp = std::chrono::sys_time<std::chrono::milliseconds> {
    std::chrono::milliseconds{js_timestamp_ms}
  };
  auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
                   tp.time_since_epoch()
                 ).count();
  rtc.adjust(DateTime(static_cast<uint32_t>(seconds)));
}

String ExtRTCClass::time() {
  if (noRTCModule) {
    return "";
  }
  DateTime now = ExtRTC.now();

  return String(now.hour()) + " : " + String(now.minute());

  //    return std::format("{:%Y-%m-%dT%H:%M:%SZ}", tp).c_str();
}

String printLocalTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "none";
  }
  char buffer[30];
  // Format: YYYY-MM-DD HH:MM:SS
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);;
  return String(buffer);
}

String ExtRTCClass::ntp() {
  const char* ssid = Config.getNTPWifiSSID().c_str();
  const char* password = Config.getNTPWifiPwd().c_str();

  const char* ntpServer = Config.getNTPUrl().c_str();
  const long  gmtOffset_sec = 0;//3 * 3600;
  const int   daylightOffset_sec = 0;


  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  ntpRequested = true;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  return printLocalTime();
}

String ExtRTCClass::init(String cachedTs) {
  Wire.begin(QWIIC_I2C_SDA, QWIIC_I2C_SCL);

  if (!rtc.begin(&Wire)) {
    //    Keyboard.print("Error");
    noRTCModule = true;
    if (Config.getNTPStatus() == "onload") {
      return this->ntp();
    }
    return "";
    //    while (1) delay(10);
  }


  long long js_timestamp_ms = strtoll(cachedTs.c_str(), nullptr, 10);;
  auto tp = std::chrono::sys_time<std::chrono::milliseconds> {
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
  if (noRTCModule) {

    if (Config.getNTPStatus() == "ondemnd" && !ntpRequested) {
      this->ntp();
    } else {
      return DateTime();
    }
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      return "none";
    }
    DateTime dt(
      timeinfo.tm_year + 1900, // Year (e.g., 126 + 1900 = 2026)
      timeinfo.tm_mon + 1,     // Month (1-12)
      timeinfo.tm_mday,        // Day (1-31)
      timeinfo.tm_hour,        // Hour (0-23)
      timeinfo.tm_min,         // Minute (0-59)
      timeinfo.tm_sec          // Second (0-59)
    );
    return dt;
  }
  return rtc.now();
}

// Bind the global alias to the singleton instance
ExtRTCClass& ExtRTC = ExtRTCClass::getInstance();
