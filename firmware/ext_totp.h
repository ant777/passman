#pragma once
#include <Arduino.h>
#include "ext_totp.h"

class ExtTOTPClass {
  private:
    ExtTOTPClass() = default;

  public:
    ExtTOTPClass(const ExtTOTPClass&) = delete;
    ExtTOTPClass& operator=(const ExtTOTPClass&) = delete;

    static    ExtTOTPClass& getInstance();
    void      decode(const char* googleSecretBase32);
    void      getCode(long ts);

};

// Expose a clean global alias
extern ExtTOTPClass& ExtTOTP;
