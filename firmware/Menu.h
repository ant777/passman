#ifndef Menu_h
#define Menu_h
#include "Type.h"
#include <string>

#include <TFT_eSPI.h>
#include <Arduino.h> // Required for Arduino-specific types like Serial or String

struct MenuDescriptor{
  int itemsCount;
  String items[10];
};

class Menu {
  public:
    Menu(TFT_eSPI& tft);
//    int currentItem = 0;
    void render(String label = "Password");
    void next();
    void open();
    void back();
    void setPassKey(uint32_t key);
    void setWifiAPConfig(const char* ssid, const char* pwd, String url);
    int getCurrentInd();
    void setLabels(String labels[4]);
    void setLocale(String locale);
    void setIsBtMode(bool isBtMode);
    void setColor(uint16_t fontColor, uint16_t bgColor);
    void setTheme(Theme theme);
  private:
    TFT_eSPI& tft;
    Theme theme;
    uint16_t fontColor;
    uint16_t bgColor;
    int currentInd = 0;
    String labels[4];
    String locale;
    bool isBtMode;
    uint32_t passKey;
    const char* wifiAPSSID;
    const char* wifiAPPwd;
    String wifiAPUrl = "";
};

#endif
