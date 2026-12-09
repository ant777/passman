#pragma once
#include <Arduino.h>
#include "Type.h"

class ParserClass {
  private:
    ParserClass() = default;

  public:
    ParserClass(const ParserClass&) = delete;
    ParserClass& operator=(const ParserClass&) = delete;

    static    ParserClass& getInstance();
    CardFile  card(String fileContents);
    NoteFile  note(String fileContents);
    PwdFile   pwd(String fileContents);
    std::vector<String> pwdHistory(String fileContents);
};

// Expose a clean global alias
extern ParserClass& Parser;
