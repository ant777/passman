#include "Parser.h"
#include "Type.h"


//CardFile parseCardFile(String fileContents, bool toCurrent = true) {
//  
//}
//NoteFile parseNoteFile(String fileContents, bool toCurrent = true) {
//}
ParserClass& ParserClass::getInstance() {
  static ParserClass instance;
  return instance;
}

std::vector<String> ParserClass::pwdHistory(String fileContents) {
  
    std::vector<String> prevPwd;
    char contents[4096];
    strcpy(contents, fileContents.c_str());
    char* pch = strtok(contents, "\n");
    String parsedService = String(pch);
    pch = strtok(NULL, "\n");
    String parsedLogin = String(pch);
    pch = strtok(NULL, "\n");
    String parsedPwdRule = String(pch);
    char *last_token = NULL;
    char *prev_token = NULL;

    // Loop through all tokens, keeping track of the last one found
    while (pch != NULL) {
        prev_token = last_token;
        last_token = pch;        // Save the current token
        pch = strtok(NULL, "\n"); // Get the next token
        if (pch != NULL) {
          prevPwd.push_back(pch); 
        }
    }
    String parsedPwd = String(last_token);
    String parsedPrevPwd = String(prev_token);
    parsedPwd.trim();
    parsedPrevPwd.trim();
    parsedPwdRule.trim();
    parsedService.trim();
    parsedLogin.trim();
//    if (toCurrent) {
//      currentService = parsedService;
//      currentLogin = parsedLogin;
//      currentPwdRule = parsedPwdRule;
//      currentPrevPwd = parsedPrevPwd;
//      currentPwd = parsedPwd;
//    }
//    parsedResult[0] = parsedService;
//    parsedResult[1] = parsedLogin;
//    parsedResult[2] = parsedPwdRule;
//    parsedResult[3] = parsedPwd;
    
    std::vector<String> res;
//    res.service = parsedService; 
//    res.login = parsedLogin; 
//    res.pwdRule = parsedPwdRule; 
//    res.prevPwd = parsedPrevPwd; 
//    res.pwd = parsedPwd;
    return prevPwd;
}
PwdFile ParserClass::pwd(String fileContents) {
    char contents[4096];
    strcpy(contents, fileContents.c_str());
    char* pch = strtok(contents, "\n");
    String parsedService = String(pch);
    pch = strtok(NULL, "\n");
    String parsedLogin = String(pch);
    pch = strtok(NULL, "\n");
    String parsedPwdRule = String(pch);
    char *last_token = NULL;
    char *prev_token = NULL;

    // Loop through all tokens, keeping track of the last one found
    while (pch != NULL) {
        prev_token = last_token;
        last_token = pch;        // Save the current token
        pch = strtok(NULL, "\n"); // Get the next token
    }
    String parsedPwd = String(last_token);
    String parsedPrevPwd = String(prev_token);
    parsedPwd.trim();
    parsedPrevPwd.trim();
    parsedPwdRule.trim();
    parsedService.trim();
    parsedLogin.trim();
//    if (toCurrent) {
//      currentService = parsedService;
//      currentLogin = parsedLogin;
//      currentPwdRule = parsedPwdRule;
//      currentPrevPwd = parsedPrevPwd;
//      currentPwd = parsedPwd;
//    }
//    parsedResult[0] = parsedService;
//    parsedResult[1] = parsedLogin;
//    parsedResult[2] = parsedPwdRule;
//    parsedResult[3] = parsedPwd;
    
    PwdFile res;
    res.service = parsedService; 
    res.login = parsedLogin; 
    res.pwdRule = parsedPwdRule; 
    res.prevPwd = parsedPrevPwd; 
    res.pwd = parsedPwd;
    return res;
}

CardFile ParserClass::card(String fileContents) {
    char contents[4096];
    strcpy(contents, fileContents.c_str());
    char* pch = strtok(contents, "\n");
    String parsedTitle = String(pch);
    pch = strtok(NULL, "\n");
    String parsedName = String(pch);
    pch = strtok(NULL, "\n");
    String parsedNumber = String(pch);
    pch = strtok(NULL, "\n");
    String parsedExp = String(pch);
    pch = strtok(NULL, "\n");
    String parsedCVC = String(pch);
    pch = strtok(NULL, "\n");
    String parsedPIN = String(pch);
    CardFile res;
    res.title = parsedTitle; 
    res.name = parsedName; 
    res.number = parsedNumber; 
    res.exp = parsedExp; 
    res.cvc = parsedCVC; 
    res.pin = parsedPIN;
    return res;
}

NoteFile ParserClass::note(String fileContents) {
    String title = fileContents.substring(0, fileContents.indexOf('\n'));
    String contents = fileContents.substring(fileContents.indexOf('\n') + 1);
//    if (toCurrent) {
//      currentService = title;
//      currentLogin = contents;
//      currentPwd = contents;
//    }
    NoteFile res;
    res.title = title; 
    res.contents = std::string(contents.c_str());
    return res;
}

// Bind the global alias to the singleton instance
ParserClass& Parser = ParserClass::getInstance();
