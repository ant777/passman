#include "Config.h"
#include "Type.h"
#include "general_config.h"

int maxPwdStringSize = MAX_STRING_SIZE;
String ntpStatus = "";
String ntpWifiSSID = "";
String ntpWifiPwd = "";
String ntpUrl = "";


ConfigClass& ConfigClass::getInstance() {
  static ConfigClass instance;
  return instance;
}

int ConfigClass::getMaxPwdStringSize() {
  return maxPwdStringSize;
}
int ConfigClass::getDefaultMaxPwdStringSize() {
  return MAX_STRING_SIZE;
}

void ConfigClass::setMaxPwdStringSize(int value) {
  maxPwdStringSize = value;
}

void ConfigClass::setNTPConfig(String status, String wifiSSID, String wifiPwd, String ntpUrl) {
  ntpStatus = status;
 ntpWifiSSID = wifiSSID;
 ntpWifiPwd = wifiPwd;
 ntpUrl = ntpUrl;
}
String ConfigClass::getNTPStatus() {
  return ntpStatus;
}
String ConfigClass::getNTPWifiSSID() {
  return ntpWifiSSID;
}
String ConfigClass::getNTPWifiPwd() {
  return ntpWifiPwd;
}
String ConfigClass::getNTPUrl() {
  return ntpUrl;
}

// Bind the global alias to the singleton instance
ConfigClass& Config = ConfigClass::getInstance();
