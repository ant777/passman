#pragma once
#include <Arduino.h>
#include "Config.h"

class ConfigClass {
  private:
    ConfigClass() = default;

  public:
    ConfigClass(const ConfigClass&) = delete;
    ConfigClass& operator=(const ConfigClass&) = delete;

    static    ConfigClass& getInstance();
    int       getMaxPwdStringSize();
    int       getDefaultMaxPwdStringSize();
    void      setMaxPwdStringSize(int value);
    void      setNTPConfig(String status, String wifiSSID, String wifiPwd, String ntpUrl);
    String    getNTPStatus();
    String    getNTPWifiSSID();
    String    getNTPWifiPwd();
    String    getNTPUrl();
};

// Expose a clean global alias
extern ConfigClass& Config;
