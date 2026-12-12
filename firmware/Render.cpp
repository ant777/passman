#include "Render.h"
#include "Type.h"
#include "ext_rtc.h"
#include "ext_totp.h"

int itemCurrentIndex = 0;
int itemStartIndex = 0;
int itemCount = 0;
int listTopOffset = 0;
String renderedList[5];
bool listHideNPP = false;
bool shouldRenderTime = false;
bool shouldRenderTOTP = false;


RenderClass& RenderClass::getInstance() {
  static RenderClass instance;
  return instance;
}


void RenderClass::time(TFT_eSPI &tft, Theme &theme) {
  shouldRenderTime = true;
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(theme.highlightColor, theme.bgColor);
  DateTime now = ExtRTC.now();

  tft.drawString(String(now.hour()) + ":" + String(now.minute()) + ":" + String(now.second()), 60, 55);
//  Keyboard.print();
}

void RenderClass::totp(TFT_eSPI &tft, Theme &theme) {
  shouldRenderTOTP = true;
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(theme.highlightColor, theme.bgColor);
  DateTime nowT = ExtRTC.now();
  String code = ExtTOTP.getCode(nowT.unixtime());

  tft.drawString(code, 50, 0);
//  Keyboard.print();
}

void RenderClass::tick(TFT_eSPI &tft, Theme &theme) {
  if (shouldRenderTOTP) {
    totp(tft, theme);
  }
  if (shouldRenderTime) {
    time(tft, theme);
  }
}

void RenderClass::reset() {
  shouldRenderTime = false;
  shouldRenderTOTP = false;
}


void RenderClass::note(TFT_eSPI &tft, Theme &theme, NoteFile &fileData) {
  static int16_t bx, by; static uint16_t bw, bh;
  String title = String(fileData.title.c_str());
  String contents = String(fileData.contents.c_str());
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(theme.highlightColor, theme.bgColor);
  bw = tft.textWidth(title);
  bh = tft.fontHeight();
  //  bx = (tft.width()  - (int)bw) / 2;
  bx = 0;
  by = 2;
  tft.setTextFont(4);
  
  tft.drawString(title, bx, by);

  tft.setTextFont(4);
  tft.setTextColor(theme.titleColor, theme.bgColor);
  bw = tft.textWidth(contents);
  bh = tft.fontHeight();
  //  bx = (tft.width() - (int)bw) / 2;
  bx = 0;
  by = (tft.height() - (int)bh) / 2;
  tft.drawString(contents, bx, by);
}
void RenderClass::pwd(TFT_eSPI &tft, Theme &theme, PwdFile &fileData) {
  static int16_t bx, by; static uint16_t bw, bh;

    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(4);
    bw = tft.textWidth(fileData.login);
    bh = tft.fontHeight();
    //  bx = (tft.width() - (int)bw) / 2;
    bx = 0;
    by = 2;
  
    tft.setTextColor(theme.highlightColor, theme.bgColor);
    tft.drawString(fileData.service, bx, by);
    tft.setTextColor(theme.titleColor, theme.bgColor);
    bw = tft.textWidth(fileData.login);
    bh = tft.fontHeight();
    //  bx = (tft.width() - (int)bw) / 2;
    bx = 0;
    by = (tft.height() - (int)bh) / 2;
    tft.drawString(fileData.login, bx, by);

    tft.setTextFont(4);
    tft.setTextColor(theme.fontColor, theme.bgColor);
    bw = tft.textWidth(fileData.pwd);
    bh = tft.fontHeight();
    //  bx = (tft.width() - (int)bw) / 2;       
    bx = 0;
    by = (tft.height() - (int)bh - 2);
    tft.drawString(fileData.pwd, bx, by);
    this->totp(tft, theme);
}

void RenderClass::card(TFT_eSPI &tft, Theme &theme, CardFile &fileData) {
  static int16_t bx, by; static uint16_t bw, bh;
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.highlightColor, theme.bgColor);
  bw = tft.textWidth(fileData.title);
  bh = tft.fontHeight();
  //  bx = (tft.width()  - (int)bw) / 2;
  bx = 0;
  by = 2;
  tft.setTextFont(4);
  tft.drawString(fileData.title, bx, by);
  bh = tft.fontHeight();
  tft.setTextColor(theme.fontColor, theme.bgColor);
  by = ((int)bh);
  tft.drawString(fileData.name, bx, by);
  by = (2*(int)bh);
  tft.setTextColor(theme.fontColor, theme.bgColor);
  tft.drawString(fileData.number, bx, by);
  by = (3*(int)bh);
  tft.drawString(fileData.cvc, bx, by);
  tft.drawString(fileData.exp, bx+40, by);
  tft.drawString(fileData.pin, bx+90, by);
}
String RenderClass::getCurrentItem() {
  return renderedList[itemCurrentIndex];
}
void RenderClass::listNextItem(TFT_eSPI &tft, Theme &theme) {
  static int16_t bx, by; static uint16_t bw, bh;
  tft.setTextFont(2);
  bh = tft.fontHeight();
  bx = 0;
  by = listTopOffset;
  int nextIndex = itemCurrentIndex + 1;
  if (nextIndex > itemCount-1 || String("") == renderedList[nextIndex]) {
    nextIndex = 0;
  }
  tft.fillRect(0, listTopOffset + itemCurrentIndex*bh, 500, bh, theme.bgColor);
  tft.fillRect(0, listTopOffset + nextIndex*bh, 500, bh, theme.bgColor);
    String nppN = String(itemStartIndex + nextIndex+1) + String(". ");
    String npp = String(itemStartIndex + itemCurrentIndex+1) + String(". ");
    if(listHideNPP) {
      nppN = "";
      npp = "";
    }
    tft.setTextColor(theme.highlightColor, theme.highlightColor);
    tft.drawString(nppN + renderedList[nextIndex], 0, listTopOffset+nextIndex*bh);
    tft.setTextColor(theme.fontColor, theme.fontColor);
    tft.drawString(npp + renderedList[itemCurrentIndex], 0, listTopOffset+itemCurrentIndex*bh);
    itemCurrentIndex = nextIndex;

}
void RenderClass::list(TFT_eSPI &tft, Theme &theme, String list[5], int selectedInd, int startInd, bool hideNPP, int topOffset) {
  itemCurrentIndex = selectedInd;
  itemStartIndex = startInd;
  listTopOffset = topOffset;
  listHideNPP = hideNPP;
  itemCount = 0;
  for (int i = 0; i < theme.listMaxItemsCount; i++) {
    String str = list[i];
    str.trim();
    if(str) {
      itemCount+=1;
      renderedList[i] = str;
    }else {
      
      renderedList[i] = "";
    }
  }
  
  tft.fillScreen(theme.bgColor);
  tft.setTextFont(2);
  
  static int16_t bx, by; static uint16_t bw, bh;
  bh = tft.fontHeight();
  bx = 0;
  by = topOffset;
  for (int i = 0; i < theme.listMaxItemsCount; i ++) {
    const String npp = String(startInd + i+1) + String(". ");

    if (i == selectedInd) {
      
      tft.setTextColor(theme.highlightColor, theme.highlightColor);
    }
    if(list[i] != "") {
      if(!!hideNPP) {
        tft.drawString(list[i], bx, by + i*bh);
      }else {
        tft.drawString(npp + list[i], bx, by + i*bh);
      }
    }
    tft.setTextColor(theme.fontColor, theme.fontColor);
  }
}

void RenderClass::empty(TFT_eSPI &tft, Theme &theme) {
  
    static int16_t bx, by; static uint16_t bw, bh;
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(theme.highlightColor, theme.bgColor);
    bw = tft.textWidth("Empty");
    bh = tft.fontHeight();
      bx = (tft.width()  - (int)bw) / 2;
      by = (tft.height()  - (int)bh) / 2;
    tft.drawString("Empty", bx, by);
}


void RenderClass::confirmation(TFT_eSPI &tft, Theme &theme, String text, String type) {
  itemCurrentIndex = 1;
  String list[5] = {"Yes", "No", "", "", ""};
  if (type == "gen"){
    itemCurrentIndex = 0;
    String list[5] = {"Yes", "overwrite", "retry", "", ""};
  }
  this->list(tft, theme, list, itemCurrentIndex , 0, true, 30);
//  tft.fillScreen(theme.bgColor);
  tft.setTextFont(4);
  tft.setTextColor(theme.titleColor, theme.titleColor);
  tft.drawString(text, 0, 0);
  static int16_t bx, by; static uint16_t bw, bh;
  //  char* pch = strtok(sourceStr, ",");
  bh = tft.fontHeight();
  bx = 0;
  by = 2;
}

// Bind the global alias to the singleton instance
RenderClass& Render = RenderClass::getInstance();
