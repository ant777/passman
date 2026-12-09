#ifndef Type_h
#define Type_h

#include <Arduino.h> // Required for Arduino-specific types like Serial or String
#include <string>

struct NoteFile {
  String title;
  std::string contents;
};

struct CardFile {
  String title;
  String name;
  String number;
  String exp;
  String cvc;
  String pin;
};

struct PwdFile {
  String service;
  String login;
  String pwdRule;
  String pwd;
  String prevPwd;
};

struct Theme {
  uint16_t bgColor;
  uint16_t highlightColor;
  uint16_t fontColor;
  uint16_t titleColor;
  int listMaxItemsCount;
};

#endif
