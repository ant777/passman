#include "Config.h"
#include "Type.h"
#include "general_config.h"

int maxPwdStringSize = MAX_STRING_SIZE;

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

// Bind the global alias to the singleton instance
ConfigClass& Config = ConfigClass::getInstance();
