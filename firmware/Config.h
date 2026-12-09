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
};

// Expose a clean global alias
extern ConfigClass& Config;
