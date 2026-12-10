#include "ext_totp.h"
#include "Type.h"
#include <Arduino.h>
#include "TOTP.h"

uint8_t hmacKey[32];
int keyLength = 0;
TOTP* totp = nullptr;

int base32Decode(const char* encoded, uint8_t* result, int bufSize) {
  int buffer = 0;
  int bitsLeft = 0;
  int count = 0;

  for (const char* ptr = encoded; *ptr != '\0'; ++ptr) {
    char ch = *ptr;
    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '-') continue;
    if (ch == '=') break;

    int val = 0;
    if (ch >= 'A' && ch <= 'Z') {
      val = ch - 'A';
    } else if (ch >= 'a' && ch <= 'z') {
      val = ch - 'a';
    } else if (ch >= '2' && ch <= '7') {
      val = ch - '2' + 26;
    } else {
      return -1;
    }

    buffer <<= 5;
    buffer |= val;
    bitsLeft += 5;

    if (bitsLeft >= 8) {
      if (count >= bufSize) return -1; 
      result[count++] = (buffer >> (bitsLeft - 8)) & 0xFF;
      bitsLeft -= 8;
    }
  }
  return count;
}

ExtTOTPClass& ExtTOTPClass::getInstance() {
  static ExtTOTPClass instance;
  return instance;
}

String ExtTOTPClass::decode(const char* googleSecretBase32) {
  keyLength = base32Decode(googleSecretBase32, hmacKey, sizeof(hmacKey));
  if (keyLength > 0) {
    totp = new TOTP(hmacKey, keyLength);
  } else {
    Serial.println("Error!");
  }

  return String(keyLength);
}

String ExtTOTPClass::getCode(long ts) {
  if (totp == nullptr) {
    return "";
  }
  return totp->getCode(ts);
}

// Bind the global alias to the singleton instance
ExtTOTPClass& ExtTOTP = ExtTOTPClass::getInstance();
