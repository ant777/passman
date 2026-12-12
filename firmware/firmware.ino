//#define USE_NIMBLE
//#define   REV_ADKEYPAD
//#define   REV_ST7735
#include "BleKeyboard.h"
#include "esp_system.h"
#include "esp_mac.h"
#include "SD_MMC.h"
#include "Type.h"
#include "Config.h"
#include "Parser.h"
#include "Render.h"
#include "AsyncQueue.h"
#include "Led.h"
#include "ext_totp.h"
#include "ext_rtc.h"
BleKeyboard bleKeyboard;

//#include "FS.h"
//#include "SPI.h"

//#include "driver/sdmmc_host.h"
//#include "driver/sdspi_host.h"
//#include "esp_vfs_fat.h"
#include "pin_config.h"
//#include "sdmmc_cmd.h"
#include "USBMSC.h"

#include "USB.h"
#include "Menu.h"
#include "USBHIDKeyboard.h"

//#include "ff.h" // FatFs include file
#include "TFT_eSPI.h"
#include "OneButton.h" // https://github.com/mathertel/OneButton


#include "menu_config.h"
#include "general_config.h"
#include "color_config.h"
#include "locale.h"


#include <iostream> // std::cout
#include <string>
#include <algorithm> // std::sort, std::copy
#include <iterator> // std::ostream_iterator
#include <sstream> // std::istringstream
#include <vector>
#include <cctype> // std::isdigit
#include <Preferences.h>

Preferences preferences;
int restartCount = 0;



#define MOUNT_POINT "/sdcard"
sdmmc_card_t *card;
USBHIDKeyboard Keyboard;
TFT_eSPI tft = TFT_eSPI();
#define MAX_LINES 50
#define MAX_LINE_LENGTH 256

#define BTN_PIN     0
#define ADC_PIN     1
#ifndef REV_ADKEYPAD
OneButton button(BTN_PIN, true);
#else
OneButton btn1(-1, true);
OneButton btn2(-1, true);
OneButton btn3(-1, true);
OneButton btn4(-1, true);
OneButton btn5(-1, true);
#endif
USBMSC MSC;
//FILE file;
//
//char feedRowParser() {
//  return file.read();
//}
//bool rowParserFinished() {
//  return ((file.available()>0)?false:true);
//}

int currentInd = 0;
String currentService;
String currentLogin;
String currentPwdRule;
String currentPwd;
String currentPrevPwd;




uint16_t THEME_BG_COLOR = THEME_DARK_BG_COLOR;
uint16_t THEME_HIGHLIGHT_COLOR = THEME_DARK_HIGHLIGHT_COLOR;
uint16_t THEME_FONT_COLOR = THEME_DARK_FONT_COLOR;
uint16_t THEME_TITLE_COLOR = THEME_DARK_TITLE_COLOR;
Theme theme;

const String LOCALIZED[1][7] = {
  {"Yes", "No", "Passwords", "Credit Cards", "Notes", "Recent", "Re-try"}
};

String LABEL_YES = "";
String LABEL_NO = "";
String LABEL_PASSWORDS = "";
String LABEL_CREDIT_CARDS = "";
String LABEL_NOTES = "";
String LABEL_RECENTS = "";
String LABEL_RETRY = "";

Menu sectionsMenu(tft);
AsyncQueue asyncQueue;
void loadLocale(int localeInd = 0) {
  LABEL_YES = LOCALIZED[localeInd][0];
  LABEL_NO = LOCALIZED[localeInd][1];
  LABEL_PASSWORDS = LOCALIZED[localeInd][2];
  LABEL_CREDIT_CARDS = LOCALIZED[localeInd][3];
  LABEL_NOTES = LOCALIZED[localeInd][4];
  LABEL_RECENTS = LOCALIZED[localeInd][5];
  LABEL_RETRY = LOCALIZED[localeInd][6];
}

int prevScreenType = 0;
int screenType = -1; // -1 - icons menu, 0 - passwords, 1 - main menu, 2 - edit menu, 3 - edit screen input, 4 - ble confirmation, 5 - pwd history list

//USBCDC USBSerial;
// use this option for OSX.
// Comment it out if using Windows or Linux:
char ctrlKey = KEY_LEFT_GUI;
// use this option for Windows and Linux.
// leave commented out if using OSX:
//  char ctrlKey = KEY_LEFT_CTRL;
File root;

int line_count = 0;
char lines_array[MAX_LINES][MAX_LINE_LENGTH];
String parsedResult[4];

std::vector<std::string> filenames;
std::vector<std::string> cardnames;
std::vector<std::string> notenames;
const int MAX_FILES = 50;

const int FILE_TYPE_PWD = 0;
const int FILE_TYPE_CARD = 1;
const int FILE_TYPE_NOTE = 2;
int fileType = FILE_TYPE_PWD; // 0 - pwd, 1 - cards, 2 - notes
String sortingPwdConf = "";
String sortingNoteConf = "";
String sortingCardConf = "";
bool showRecents = false;

std::vector<std::string> getFilenames(String specificType = "", bool forceType = false) {
  int type = fileType;
  if (showRecents && !forceType) {
    // Open NVS namespace "my-app" in read-write mode (false)
    preferences.begin("passman", false);

    // Read the stored value for "counter", default to 0 if not yet set
    String str = preferences.getString("recents", "");
    char contents[1024];
    strcpy(contents, str.c_str());
    char* token = strtok (contents, ",");
    std::vector<std::string> recentnames;
    while (token != NULL) {
      recentnames.push_back(std::string(token));
      token = strtok(NULL, ",");
    }
    preferences.end();
    return recentnames;
  }
  if (specificType == "pwd") {
    type = FILE_TYPE_PWD;
  } else if (specificType == "note") {
    type = FILE_TYPE_NOTE;
  } else if (specificType == "card") {
    type = FILE_TYPE_CARD;
  }

  if (type == FILE_TYPE_CARD) {
    return cardnames;
  } else if (type == FILE_TYPE_NOTE) {
    return notenames;
  }
  return filenames;
}

struct FileInfo {
  char name[20]; // Buffer for the file name
  // Add other fields you want to sort by, e.g.,
  // unsigned long size;
  // time_t modifiedTime;
};
FileInfo fileList[MAX_FILES]; // Array to hold file info

int fileCount = 0;

bool autopressEnter = false;
bool connectionConfirmation = true;
bool autostartBluetooth = false;
String bleSecurityParam = "default";
bool autostartWifi = false;
bool passListEnabled = false;
bool passListVisible = true;
bool passListActive = false;
bool enqueuePwdGenerate = false;

String locale = "en";

bool hasUpdatesService = false;
bool hasUpdatesLogin = false;
bool hasUpdatesPwdRule = false;



bool isDemo = false;

File getRoot() {
  return SD_MMC.open("/");
}




uint32_t AUTH_PASSKEY = uint32_t(random(1000, 9999));
void setAuthPasskey(uint32_t key) {
  AUTH_PASSKEY = key;
  sectionsMenu.setPassKey(key);
};

bool isBTKeyboardModeActive = false;

uint8_t generatedMac[6];

void generateRandomLocalMac(uint8_t mac[6]) {
  esp_fill_random(mac, 6);
  mac[0] = (mac[0] & 0xFC) | 0x02;
}

void toggleKeyboardMode(bool reenable = false) {
  preferences.begin("passman", false);
  if (!reenable) {
    isBTKeyboardModeActive = !isBTKeyboardModeActive;
    preferences.putString("mode", isBTKeyboardModeActive ? "bt" : "");
    ESP.restart();
  }
  if (isBTKeyboardModeActive) {

    generateRandomLocalMac(generatedMac);
    esp_err_t err = esp_base_mac_addr_set(generatedMac);
    if (err != ESP_OK) {
      Serial.printf("Error setting MAC: %s\n", esp_err_to_name(err));
    }
    setAuthPasskey(bleKeyboard.begin(bleSecurityParam));
    bleKeyboard.setBatteryLevel(100);
    bleKeyboard.setDelay(30);
    LED.setBlue();
    LED.setBlinking();
  } else if (autostartBluetooth) {

    setupBLEServer();
  } else if (autostartWifi) {

    // Define your custom MAC address (ensure bit 0 of the first byte is NOT 1)
    uint8_t new_mac[6];
    esp_base_mac_addr_get(new_mac);
    new_mac[5] = new_mac[5] + 1;
    // Set the base MAC address (affects both Wi-Fi and Bluetooth)
    esp_base_mac_addr_set(new_mac);


    preferences.end();


    //    setupBLEServer();
  }
}

bool enableFirstLetterCapsQuirk = false;
void keyboardPrint(String val) {
  if (isBTKeyboardModeActive) {
    for (unsigned int i = 0; i < val.length(); i++) {
      bleKeyboard.write(val[i]);
      delay(15);
    }
  } else {
    if (enableFirstLetterCapsQuirk) {
      Keyboard.print("_");
    }
    Keyboard.print(val);

    if (enableFirstLetterCapsQuirk) {
      Keyboard.write(KEY_HOME);
      Keyboard.write(KEY_DELETE);
      Keyboard.write(KEY_END);
    }
  }
}

String getCurrentFileName() {
  return '/' + String(getFilenames()[currentInd].c_str());
}

bool compareNat(const std::string& a, const std::string& b)
{
  if (a.empty())
    return true;
  if (b.empty())
    return false;
  if (std::isdigit(a[0]) && !std::isdigit(b[0]))
    return true;
  if (!std::isdigit(a[0]) && std::isdigit(b[0]))
    return false;
  if (!std::isdigit(a[0]) && !std::isdigit(b[0]))
  {
    if (std::toupper(a[0]) == std::toupper(b[0]))
      return compareNat(a.substr(1), b.substr(1));
    return (std::toupper(a[0]) < std::toupper(b[0]));
  }

  // Both strings begin with digit --> parse both numbers
  std::istringstream issa(a);
  std::istringstream issb(b);
  int ia, ib;
  issa >> ia;
  issb >> ib;
  if (ia != ib)
    return ia < ib;

  // Numbers are the same --> remove numbers and recurse
  std::string anew, bnew;
  std::getline(issa, anew);
  std::getline(issb, bnew);
  return (compareNat(anew, bnew));
}

void read_file_to_array(fs::FS &fs) {

  // --- 1. Mount the file system (SPIFFS example) ---
  // Make sure you have initialized SPIFFS somewhere in your app_main or setup function
  // For ESP-IDF setup, refer to the official documentation or tutorials.

  const char *filename = "/sdcard/file.txt";


  //    File file = fs.open("/file.txt");
  // --- 2. Open the file for reading ---
  FILE *f = fopen(filename, "r");
  if (f == NULL) {
    ESP_LOGE("TAG", "Failed to open file for reading");
    return;
  }

  // --- 3. Read lines using fgets in a loop ---
  // fgets reads an entire line up to (n-1) characters or a newline character,
  // storing the result (including the newline) and appending a null terminator.
  while (fgets(lines_array[line_count], MAX_LINE_LENGTH, f) != NULL) {
    // Optional: Remove the trailing newline character '\n' for cleaner strings.
    size_t len = strlen(lines_array[line_count]);
    Serial.println(lines_array[line_count]);
    if (len > 0 && lines_array[line_count][len - 1] == '\n') {
      lines_array[line_count][len - 1] = '\0';
    }

    line_count++;

    // Stop if we reach the maximum number of lines our array can hold
    if (line_count >= MAX_LINES) {
      ESP_LOGW("TAG", "Reached max lines limit. Stopping read.");
      break;
    }
  }

  // --- 4. Close the file ---
  fclose(f);
  Serial.printf("File read successfully. Total lines: %d", line_count);

  // --- 5. Access the data stored in the array (for demonstration) ---
  for (int i = 0; i < line_count; i++) {
    //      Serial.println("========");
    //        Serial.printf("Line %d: %s", i + 1, lines_array[i]);
  }
}

void dump() {
}



void scanDir(bool runPwdStringSizeAlign = false) {
  File root = SD_MMC.open("/");// Read all filenames into the vector
  while (true) {
    File entry = root.openNextFile();
    if (!entry) {
      break; // No more files
    }
    String fileName = (String)entry.name();
    if (fileName.indexOf(".pwd") != -1) {

      filenames.push_back(std::string(entry.name()));
      entry.close();
      entry.flush();
      if (runPwdStringSizeAlign) {
          updatePwdData(SD_MMC, ("/"+fileName).c_str(), true);
      }

    } else if (fileName.indexOf(".card") != -1) {

      // Convert File entry name (char*) to std::string and add to vector
      cardnames.push_back(std::string(entry.name()));

    } else if (fileName.indexOf(".note") != -1) {

      // Convert File entry name (char*) to std::string and add to vector
      notenames.push_back(std::string(entry.name()));

    }
    entry.close();
  }
  root.close();

}


void sortFiles() {
  std::sort(filenames.begin(), filenames.end(), compareNat);
  std::sort(cardnames.begin(), cardnames.end(), compareNat);
  std::sort(notenames.begin(), notenames.end(), compareNat);

}

const int PASS_LIST_SIZE = 5;
String passList[PASS_LIST_SIZE];

void setPwdToResult(PwdFile pwdFile, bool toCurrent = true) {

  if (toCurrent) {
    currentService = pwdFile.service;
    currentLogin = pwdFile.login;
    currentPwdRule = pwdFile.pwdRule;
    currentPrevPwd = pwdFile.prevPwd;
    currentPwd = pwdFile.pwd;
  }
  parsedResult[0] = pwdFile.service;
  parsedResult[1] = pwdFile.login;
  parsedResult[2] = pwdFile.pwdRule;
  parsedResult[3] = pwdFile.pwd;
}

void getPassList(String (&arr)[PASS_LIST_SIZE]) {
  const int maxInd = getFilenames().size() - 1 > currentInd + PASS_LIST_SIZE ? currentInd + PASS_LIST_SIZE : getFilenames().size() - 1;
  int roundedCurrentInd = currentInd - currentInd % PASS_LIST_SIZE;

  for (int i = 0; i < PASS_LIST_SIZE; i++) {
    if (roundedCurrentInd + i > maxInd) {
      arr[i] = "";
    } else {
      std::string item = getFilenames()[roundedCurrentInd + i];
      String fName1 = '/' + String(item.c_str());
      //      String sortIndKey = String(";")+ String(roundedCurrentInd + i+1)+String("=");
      //      String sortNameKey = String("=")+ String(fName1.substring(1,fName1.indexOf(".")))+String(";");

      //      if (fileType == 0){
      //        if (sortingPwdConf.indexOf(sortNameKey) != -1) {
      //          sortExtra += 1;
      //          continue;
      //        }
      //        if (sortingPwdConf.indexOf(sortIndKey) != -1) {
      //          int startInd = sortingPwdConf.indexOf(sortIndKey);
      //          String overridden = sortingPwdConf.substring(startInd + sortIndKey.length(), sortingPwdConf.indexOf(";", startInd + sortIndKey.length()));

      //          fName1 = '/' + String(overridden.c_str())+".pwd";
      //
      //        }
      //      }
      String readValue = readFile(SD_MMC, fName1.c_str());
      if (fileType == 0) {

        PwdFile pwdFile = Parser.pwd(readValue);
        setPwdToResult(pwdFile);

        arr[i] = parsedResult[0] + " " + parsedResult[1];
      } else if (fileType == 2) {
        String title = readValue.substring(0, readValue.indexOf('\n'));
        String contents = readValue.substring(readValue.indexOf('\n') + 2);
        arr[i] = title + " " + contents;
      } else if (fileType == 1) {
        String title = readValue.substring(0, readValue.indexOf('\n'));
        arr[i] = title;
      }
    }
  }
}

void renderPass() {
  //
  //  tft.init();
  //  tft.setRotation(1);
  tft.fillScreen(THEME_BG_COLOR);
  static int16_t bx, by; static uint16_t bw, bh;
  size_t flength = getFilenames().size();
  if (flength < 1) {
    Render.empty(tft, theme);
    return;
  }
  if (passListEnabled && passListVisible) {
    //    static_cast<int>(float_result);
    getPassList(passList);
    Render.list(tft, theme, passList, passListActive == false ? -1 : currentInd % PASS_LIST_SIZE, currentInd - currentInd % PASS_LIST_SIZE);
    //     renderPassList(passList, passListActive == false ? -1 : currentInd % PASS_LIST_SIZE, currentInd - currentInd % PASS_LIST_SIZE);
    return;
  }

  #ifndef  REV_ST7735
  digitalWrite(TFT_LEDA_PIN, 0); // TODO comment for other rev
  #endif
  tft.setTextFont(2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  const String msg = "TEsT";
  static bool big = true;
  static uint16_t color = THEME_FONT_COLOR;
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(big ? 4 : 2);
  tft.setTextColor(color, THEME_FONT_COLOR);
  char sourceStr[512];
  strcpy(sourceStr, lines_array[currentInd]);
  //  !!

  String fileName = getCurrentFileName();
  const char* fName = fileName.c_str();
  String readValue = readFile(SD_MMC, fName);
  //    String readValue = readNextFile(root);

  if (readValue == "!" && currentInd != 0) {
    currentInd = 0;
    fileName = getCurrentFileName();
    const char* fName2 = fileName.c_str();
    root = getRoot();
    readValue = readNextFile(root);
  }
  if (readValue == "!") {
    Serial.println(lines_array[currentInd]);
    char* pch = strtok(sourceStr, ",");
    tft.setTextFont(4);
    tft.setTextColor(THEME_HIGHLIGHT_COLOR, THEME_BG_COLOR);
    bw = tft.textWidth(pch);
    bh = tft.fontHeight();
    //  bx = (tft.width()  - (int)bw) / 2;
    bx = 0;
    by = 2;
    tft.setTextDatum(TL_DATUM);
    tft.drawString(pch, bx, by);

    pch = strtok(NULL, ",");
    tft.setTextFont(4);
    tft.setTextColor(THEME_TITLE_COLOR, THEME_BG_COLOR);
    bw = tft.textWidth(pch);
    bh = tft.fontHeight();
    //  bx = (tft.width() - (int)bw) / 2;
    bx = 0;
    by = (tft.height() - (int)bh) / 2;
    tft.setTextDatum(TL_DATUM);
    tft.drawString(pch, bx, by);
    pch = strtok(NULL, ",");
    pch = strtok(NULL, ",");
    //
    tft.setTextFont(4);
    tft.setTextColor(THEME_FONT_COLOR, THEME_BG_COLOR);
    bw = tft.textWidth(pch);
    bh = tft.fontHeight();
    //  bx = (tft.width() - (int)bw) / 2;
    bx = 0;
    by = (tft.height() - (int)bh - 2);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(pch, bx, by);

  } else {

    //  updatePwd(SD_MMC, fName, String("rnd2"), MENU_ITEM_EDIT_PWD_RULES);
    //
    //  addPwd(SD_MMC, fName, String("test"));

    PwdFile pwdFile = Parser.pwd(readValue);
    setPwdToResult(pwdFile);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(4);
    tft.setTextColor(THEME_HIGHLIGHT_COLOR, THEME_BG_COLOR);
    bw = tft.textWidth(currentService);
    bh = tft.fontHeight();
    //  bx = (tft.width()  - (int)bw) / 2;
    bx = 0;
    by = 2;
    if (fileType == FILE_TYPE_CARD) {
      CardFile fileData = Parser.card(readValue);
      currentPwd = fileData.number;
      Render.card(tft, theme, fileData);
      return;
    }
    if (fileType == FILE_TYPE_NOTE) {
      NoteFile fileData = Parser.note(readValue);
      Render.note(tft, theme, fileData);

      currentService = fileData.title;
      currentLogin = String(fileData.contents.c_str());
      currentPwd = String(fileData.contents.c_str());
      return;
    }
    String kl = ExtTOTP.decode(pwdFile.pwdRule.substring(pwdFile.pwdRule.lastIndexOf("||")+2).c_str());
    Render.pwd(tft, theme, pwdFile);
  }


}

void handleLongClick() {
  if (screenType == 0) {

    screenType = 1;
    if (passListEnabled && passListVisible) {
      renderMainMenuShort();
    } else {
      renderMainMenu();
    }
  } else if (screenType == -1) {
    screenType = 1;
    renderMainMenuShort();
  } else if (screenType == 2) {
    String fileName = getCurrentFileName();
    const char* fName = fileName.c_str();
    if (hasUpdatesService) {
      updatePwd(SD_MMC, fName, currentService, MENU_ITEM_EDIT_SERVICE);
    }
    if (hasUpdatesLogin) {
      updatePwd(SD_MMC, fName, currentLogin, MENU_ITEM_EDIT_LOGIN);
    }
    if (hasUpdatesPwdRule) {
      updatePwd(SD_MMC, fName, currentPwdRule, MENU_ITEM_EDIT_PWD_RULES);

    }
    hasUpdatesService = false;
    hasUpdatesLogin = false;
    hasUpdatesPwdRule = false;

    screenType = 1;
    renderMainMenu();
  } else {
    screenType = 0;
    renderPass();
  }
  return;
}

void handleIncomingBLERequest() {
  if (connectionConfirmation) {

    screenType = 4;
    
    enqueuePwdGenerate = false;
    Render.confirmation(tft, theme, "Allow BLE connect");
  } else {
    asyncQueue.allowConnection();
  }
}

void handleClick() {
  if (screenType != -1) {
    Render.reset();
  }
  if (screenType == 0) {
    size_t length = isDemo ? 3 : getFilenames().size();
    if (passListEnabled && passListVisible && passListActive == false) {
      int nextInd = currentInd - currentInd % PASS_LIST_SIZE + PASS_LIST_SIZE;
      if (nextInd < length) {
        currentInd = nextInd;
      } else {
        currentInd = 0;
      }
    } else if (passListEnabled && currentInd < length - 1) {
      passListActive = true;
      passListVisible = true;
      if (currentInd % PASS_LIST_SIZE == PASS_LIST_SIZE - 1 || currentInd + 1 >= getFilenames().size()) {
        currentInd = currentInd - currentInd % PASS_LIST_SIZE ;
      } else {
        currentInd += 1;
      }

    } else {
      if (currentInd < length - 1) {
        currentInd += 1;
      } else {
        currentInd = 0;
      }
    }
    renderPass();
    updateCurrentStateBle();
    // Toggle built-in LED on a single click
    //  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  } else if (screenType == -1) {
    sectionsMenu.next();
  } else if (screenType == 4) {
    
    Render.listNextItem(tft, theme);
  } else if (screenType == 5) {
    //
    Render.listNextItem(tft, theme);
  } else {
    switchMenuItem();
  }
}

String suggestedNewPassword = "";
void handleDoubleClick() {
  Render.reset();
  if (screenType == 0) {

    if (passListEnabled && passListVisible && passListActive == false) {
      passListActive = true;
      renderPass();
    } else if (passListActive == true) {
      passListVisible = false;
      passListActive = false;
      renderPass();
    } else {
      // Open NVS namespace "my-app" in read-write mode (false)
      preferences.begin("passman", false);
      String recents = preferences.getString("recents", "");

      String newRecents = recents;
      newRecents.replace(getCurrentFileName() + ",", "");
      newRecents.replace("," + getCurrentFileName(), "");
      newRecents.replace(getCurrentFileName(), "");
      int ind = 0;
      int countSlashes = 0;
      while (countSlashes < 4 && ind != -1) {
        ind = newRecents.indexOf(',', ind + 1);
        if (ind != -1) {
          countSlashes += 1;
        }
      }
      if (countSlashes == 4 && ind > 0) {
        newRecents = newRecents.substring(0, ind);
      }
      preferences.putString("recents", newRecents ? getCurrentFileName() + ',' + newRecents : getCurrentFileName());

      // Close the NVS handle
      preferences.end();
      keyboardPrint(currentPwd);
      if (autopressEnter) {
        Keyboard.write(KEY_RETURN);
      }
    }
    return;
    //  Serial.println("Double Clicked!");
    //  // Turn built-in LED off on a double click
    //  digitalWrite(LED_BUILTIN, LOW);
  } else if (screenType == -1) {
    screenType = 0;
    showRecents = false;
    if (sectionsMenu.getCurrentInd() == 0) {
      fileType = 0;
    } else if (sectionsMenu.getCurrentInd() == 1) {
      showRecents = true;
    } else if (sectionsMenu.getCurrentInd() > 1) {
      fileType = sectionsMenu.getCurrentInd() - 1;
    }
    renderPass();
  } else if (screenType == 1) {


    if (getCurrentMenuItem() == MENU_ITEM_NEW) {
      createNewPwd("???", "???", "", "");
    } else if (getCurrentMenuItem() == MENU_ITEM_ENABLE_BT) {
      if (isBLERunning()) {
        stopBLEServer();
      } else {
        if (!isBTKeyboardModeActive) {
          if (isWebserverRunning()) {
            stopWebserver();
          }
          setupBLEServer();
        }
      }
    } else if (getCurrentMenuItem() == MENU_ITEM_ENABLE_WIFI) {
      if (isWebserverRunning()) {

        //        stopBLEServer();
        if (!isBTKeyboardModeActive) {
          stopWebserver();
        }
      } else {
        if (!isBTKeyboardModeActive) {

          if (isBLERunning()) {
            stopBLEServer();
          }
          startWebserver();
        }
      }
    } else if (getCurrentMenuItem() == MENU_ITEM_EDIT) {
      screenType = 2;
      renderSubMenu();
    } else if (getCurrentMenuItem() == MENU_ITEM_PREV_PWD) {
//      keyboardPrint(currentPrevPwd);
      screenType = 5;
      
      String fileName = getCurrentFileName();
      String readValue = readFile(SD_MMC, fileName.c_str());
      std::vector<String> pwdHistory = Parser.pwdHistory(readValue);
      String test[5] = {"", "", "", "", ""};
      reverse(pwdHistory.begin(), pwdHistory.end());
      for (int i = 0; i < 5; i++) {
        test[i] = pwdHistory[i];
      }
      Render.list(tft, theme, test, 0, 0);
      return;
    }  else if (getCurrentMenuItem() == MENU_ITEM_DUMP_ITEM) {
      dumpItem(currentService, currentLogin, currentPwd);
    } else if (getCurrentMenuItem() == MENU_ITEM_DUMP_ALL) {
      dumpAll(SD_MMC);
    }  else if (getCurrentMenuItem() == MENU_ITEM_EDIT_PWD_REGENERATE) {
      String fileName = getCurrentFileName();
      const char* fName = fileName.c_str();
      String newVal = generateRandomString(currentPwdRule);
      updatePwd(SD_MMC, fName, newVal, MENU_ITEM_EDIT_PWD_REGENERATE);

    }  else if (getCurrentMenuItem() == MENU_ITEM_EDIT_PWD_GENERATE) {
      enqueuePwdGenerate = true;
      screenType = 4;
      String suggestedNewPassword = generateRandomString(currentPwdRule);
      Render.confirmation(tft, theme, suggestedNewPassword, "gen");
    }  else if (getCurrentMenuItem() == MENU_ITEM_PREV_PWD) {
    }  else  {
      listDir(SD_MMC, "/", 0);
    }

    //    const char *filename = "/sdcard/file.txt";
    //    // --- 2. Open the file for reading ---
    //    FILE *f = fopen(filename, "r+");
    //    const char *data_to_write = "!";
    //    fseek(f, 2, SEEK_SET);
    //    fputs(data_to_write, f);
    //    // --- 4. Close the file ---
    //    fclose(f);

  } else if (screenType == 2) {
    if (getCurrentMenuItem() == MENU_ITEM_EDIT_PWD_REGENERATE) {
      String fileName = getCurrentFileName();
      const char* fName = fileName.c_str();
      String newVal = generateRandomString(currentPwdRule);
      updatePwd(SD_MMC, fName, newVal, MENU_ITEM_EDIT_PWD_REGENERATE);

    }  else if (getCurrentMenuItem() == MENU_ITEM_EDIT_PWD_GENERATE) {
      String newVal = generateRandomString(currentPwdRule);
      String fileName = getCurrentFileName();
      const char* fName = fileName.c_str();
      addPwd(SD_MMC, fName, newVal);
    }
  } else if (screenType == 5) {
    String txt = Render.getCurrentItem();
    keyboardPrint(txt);
  } else if (screenType == 4) {
    if (getCurrentMenuItem() == LABEL_RETRY) {
      
      enqueuePwdGenerate = true;
      screenType = 4;
      String suggestedNewPassword = generateRandomString(currentPwdRule);
      Render.confirmation(tft, theme, suggestedNewPassword, "gen");
    }
    if (Render.getCurrentItem() == "Yes") {
      if (enqueuePwdGenerate) {
//        String newVal = generateRandomString(currentPwdRule);
        String fileName = getCurrentFileName();
        const char* fName = fileName.c_str();
        addPwd(SD_MMC, fName, suggestedNewPassword);
        screenType = 0;
        enqueuePwdGenerate = false;
        renderPass();
      } else {
        allowConnection();
      }

    } else {
      //
    }
    screenType = 0;
    renderPass();
  }
}

void handleMultiClick() {
  int clicks = 0;
  #ifndef REV_ADKEYPAD
  button.getNumberClicks();
  #endif
  Render.reset();
  if (clicks == 3) {
    if (screenType == -1) {
      toggleKeyboardMode();
    } else if (screenType == 0) {
      if (passListEnabled && passListVisible && passListActive == true) {
        passListActive = false;
        renderPass();
      } else if (passListEnabled && passListVisible && !passListActive) {
        screenType = -1;
        currentInd = 0;
        sectionsMenu.render();
      } else {
        passListVisible = true;
        passListActive = false;
        renderPass();
      }
    } else {
        renderPass();
    }
  }
  if (clicks == 4) {
    if (screenType == 0) {
      keyboardPrint(currentLogin);
    }
  }
  if (clicks == 5) {
    if (screenType == 0) {
      String kl = ExtTOTP.decode(currentPwdRule.substring(currentPwdRule.lastIndexOf("||")+2).c_str());
      DateTime nowT = ExtRTC.now();
      String code = ExtTOTP.getCode(nowT.unixtime());
//      keyboardPrint(String(nowT.unixtime()));
      keyboardPrint(code);
//      keyboardPrint(code);
    }
  }
}
String getCurrentMetaString() {
  String dataF = readMeta(SD_MMC);
  return dataF;
}

String getCurrentDataString() {
  return currentService + "\n" + currentLogin + "\n" + currentPwdRule;
}

String getLocale() {
  return locale;
}

const String LIST_TERMINATION = isConnectedBle() ? "endoflist" : "endoflist\n";
const int commonDataItemLimit = 1;
String getCommonDataString(String type, int offset = 0) {

  String result = "list\n";
  String postfix = "\n";

  for (std::size_t i = offset * commonDataItemLimit; i < offset * commonDataItemLimit + commonDataItemLimit; i++) {
    if (i < getFilenames(type, true).size()) {
      std::string item = getFilenames(type, true)[i];
      const String fName1 = '/' + String(item.c_str());
      String readValue = readFile(SD_MMC, fName1.c_str());
      if (i == getFilenames(type, true).size() - 1) {
        postfix += LIST_TERMINATION;
      }
      if (type == "note") {
        NoteFile res = Parser.note(readValue);
        String val = String(res.contents.c_str());
        val.replace("\n", "%0A");
        result += String(fName1) + "||" + res.title + "||" + val.substring(0, 20) + postfix;
      } else if (type == "card") {
        CardFile res = Parser.card(readValue);
        currentPwd = res.number;
        result += String(fName1) + "||" + res.title + "||" + res.name + "||" + res.number + "||" + res.exp + "||" + res.cvc + "||" + res.pin + postfix;
      } else {
        PwdFile pwdFile = Parser.pwd(readValue);
        setPwdToResult(pwdFile);
        result += String(fName1) + "||" + parsedResult[0] + "||" + parsedResult[1] + "||" + parsedResult[2] + postfix;
      }
    }
  }
  if (0 == getFilenames(type, true).size()) {
    result += LIST_TERMINATION;

  }
  return result;
}

void loadMetaData() {

  THEME_BG_COLOR = THEME_DARK_BG_COLOR;
  THEME_HIGHLIGHT_COLOR = THEME_DARK_HIGHLIGHT_COLOR;
  THEME_FONT_COLOR = THEME_DARK_FONT_COLOR;
  THEME_TITLE_COLOR = THEME_DARK_TITLE_COLOR;

  theme.bgColor = THEME_BG_COLOR;
  theme.highlightColor = THEME_DARK_HIGHLIGHT_COLOR;
  theme.fontColor = THEME_DARK_FONT_COLOR;
  theme.titleColor = THEME_DARK_TITLE_COLOR;
  theme.listMaxItemsCount = 5;

  String dataF = readMeta(SD_MMC);
  //  dataF = "THEME_CUSTOM:255,0,0,128,0,0,255,0,0,180,46,26";
  passListEnabled = false;
  const String FLAG_NTP_STATUS = "NTP_STATUS:";
  const String FLAG_NTP_WIFI_SSID = "NTP_WIFI_SSID:";
  const String FLAG_NTP_WIFI_PWD = "NTP_WIFI_PWD:";
  const String FLAG_NTP_URL = "NTP_URL:";
  const String FLAG_BLE_SECURITY_PARAM = "BLE_SECURITY_PARAM:";
  const String FLAG_CUSTOM_MAX_PWD_STRING_SIZE = "CUSTOM_MAX_PWD_STRING_SIZE:";
  if (dataF.indexOf(FLAG_CUSTOM_MAX_PWD_STRING_SIZE) != -1) {
    int xstart = dataF.indexOf(FLAG_CUSTOM_MAX_PWD_STRING_SIZE) + FLAG_CUSTOM_MAX_PWD_STRING_SIZE.length();
    int xend = dataF.indexOf('\n', xstart);
    int customMaxStringSize = dataF.substring(xstart, xend).toInt();
    Config.setMaxPwdStringSize(customMaxStringSize);
  }
  if (dataF.indexOf("PASS_LIST_ENABLED") != -1) {
    passListEnabled = true;
  }
  if (dataF.indexOf("AUTOSTART_BLUETOOTH") != -1) {
    autostartBluetooth = true;
  }
  if (dataF.indexOf("AUTOPRESS_ENTER") != -1) {
    autopressEnter = true;
  }
  if (dataF.indexOf("CONNECTION_CONFIRMATION_DISABLED") != -1) {
    connectionConfirmation = false;
  }
  if (dataF.indexOf("QUIRK_FIRST_LETTER_CAPS") != -1) {
    enableFirstLetterCapsQuirk = true;
  }
  if (dataF.indexOf("LOCALE_RU") != -1) {
    locale = "ru";
  }
  if (dataF.indexOf(FLAG_NTP_STATUS) != -1) {
    int xstart = dataF.indexOf(FLAG_NTP_STATUS) + FLAG_NTP_STATUS.length();
    int xend = dataF.indexOf('\n', xstart);
    String ntpStatus = dataF.substring(xstart, xend);
    String ntpWifiSSID ="";
    String ntpWifiPwd ="";
    String ntpWifiUrl ="";
    if (dataF.indexOf(FLAG_NTP_WIFI_SSID) != -1) {
      int xstart = dataF.indexOf(FLAG_NTP_WIFI_SSID) + FLAG_NTP_WIFI_SSID.length();
      int xend = dataF.indexOf('\n', xstart);
      ntpWifiSSID = dataF.substring(xstart, xend);
    }
    if (dataF.indexOf(FLAG_NTP_WIFI_PWD) != -1) {
      int xstart = dataF.indexOf(FLAG_NTP_WIFI_PWD) + FLAG_NTP_WIFI_PWD.length();
      int xend = dataF.indexOf('\n', xstart);
      ntpWifiPwd = dataF.substring(xstart, xend);
    }
    if (dataF.indexOf(FLAG_NTP_URL) != -1) {
      int xstart = dataF.indexOf(FLAG_NTP_URL) + FLAG_NTP_URL.length();
      int xend = dataF.indexOf('\n', xstart);
      ntpWifiUrl = dataF.substring(xstart, xend);
    }
    Config.setNTPConfig(ntpStatus, ntpWifiSSID, ntpWifiPwd, ntpWifiUrl);
  }
  if (dataF.indexOf(FLAG_BLE_SECURITY_PARAM) != -1) {
    int xstart = dataF.indexOf(FLAG_BLE_SECURITY_PARAM) + FLAG_BLE_SECURITY_PARAM.length();
    int xend = dataF.indexOf('\n', xstart);
    bleSecurityParam = dataF.substring(xstart, xend);
  }
  //  if(dataF.indexOf("SORTING_PWD") != -1) {
  //    int sortingStart = dataF.indexOf("SORTING_PWD") + 11;
  //    int sortingEnd = dataF.indexOf('\n', sortingStart);
  //    sortingPwdConf = dataF.substring(sortingStart);
  //    if (sortingEnd != -1) {
  //      sortingPwdConf = dataF.substring(sortingStart, sortingEnd);
  //    }
  //  }
  //  if(dataF.indexOf("SORTING_NOTE") != -1) {
  //    int sortingStart = dataF.indexOf("SORTING_NOTE") + 8;
  //    int sortingEnd = dataF.indexOf('\n', sortingStart);
  //    sortingPwdConf = dataF.substring(sortingStart);
  //    if (sortingEnd != -1) {
  //      sortingNoteConf = dataF.substring(sortingStart, sortingEnd);
  //    }
  //  }
  //  if(dataF.indexOf("SORTING_CARD") != -1) {
  //    int sortingStart = dataF.indexOf("SORTING_CARD") + 8;
  //    int sortingEnd = dataF.indexOf('\n', sortingStart);
  //    sortingPwdConf = dataF.substring(sortingStart);
  //    if (sortingEnd != -1) {
  //      sortingCardConf = dataF.substring(sortingStart, sortingEnd);
  //    }
  //  }
  if (dataF.indexOf("THEME_LIGHT") != -1) {

    THEME_BG_COLOR = THEME_LIGHT_BG_COLOR;
    THEME_HIGHLIGHT_COLOR = THEME_LIGHT_HIGHLIGHT_COLOR;
    THEME_FONT_COLOR = THEME_LIGHT_FONT_COLOR;
    THEME_TITLE_COLOR = THEME_LIGHT_TITLE_COLOR;
    theme.bgColor = THEME_BG_COLOR;
    theme.highlightColor = THEME_HIGHLIGHT_COLOR;
    theme.fontColor = THEME_FONT_COLOR;
    theme.titleColor = THEME_TITLE_COLOR;

  } else if (dataF.indexOf("THEME_CUSTOM") != -1) {
    int confStart = dataF.indexOf("THEME_CUSTOM") + 13;
    int confEnd = dataF.indexOf('\n', confStart);
    String themeConf = dataF.substring(confStart);
    if (confEnd != -1) {
      themeConf = dataF.substring(confStart, confEnd);
    }
    char themeConfChar[512];
    strcpy(themeConfChar, themeConf.c_str());

    char* bgColorR = strtok(themeConfChar, ",");
    char* bgColorG = strtok(NULL, ",");
    char* bgColorB = strtok(NULL, ",");

    char* fontColorR = strtok(NULL, ",");
    char* fontColorG = strtok(NULL, ",");
    char* fontColorB = strtok(NULL, ",");

    char* hilitColorR = strtok(NULL, ",");
    char* hilitColorG = strtok(NULL, ",");
    char* hilitColorB = strtok(NULL, ",");

    char* titleColorR = strtok(NULL, ",");
    char* titleColorG = strtok(NULL, ",");
    char* titleColorB = strtok(NULL, ",");

    THEME_BG_COLOR = tft.color565(atoi(bgColorR), atoi(bgColorG), atoi(bgColorB));
    THEME_HIGHLIGHT_COLOR = tft.color565(atoi(hilitColorR), atoi(hilitColorG), atoi(hilitColorB));
    THEME_FONT_COLOR = tft.color565(atoi(fontColorR), atoi(fontColorG), atoi(fontColorB));
    THEME_TITLE_COLOR = tft.color565(atoi(titleColorR), atoi(titleColorG), atoi(titleColorB));
    theme.bgColor = THEME_BG_COLOR;
    theme.highlightColor = THEME_HIGHLIGHT_COLOR;
    theme.fontColor = THEME_FONT_COLOR;
    theme.titleColor = THEME_TITLE_COLOR;
  }
}

const char* wifiAPSSID = "Passman_AP";
const char* wifiAPPwd = "123123123";


void onSubmitNewPwd(AsyncQueue& asyncQueue, String newServiceName, String newLogin, String newPwdRule, String newPwd) {
  String newName = createNewPwd(newServiceName, newLogin, newPwdRule, newPwd);

  filenames.push_back(std::string(newName.substring(1).c_str()));
  size_t length = getFilenames().size();
  currentInd = length - 1;
  if (screenType == 1) {
    renderPass();
  }
  updateCurrentStateBle();
}
void onRequestMeta(AsyncQueue& asyncQueue) {

  if (isConnectedBle()) {

    sendMeta();
  } else {
    emitDataServerMeta();
  }
}
void onDeleteCurrent(AsyncQueue& asyncQueue) {

  //    const char* cFileName = getCurrentFileName().c_str();
  getFilenames().erase(getFilenames().begin() + currentInd);
  //    String fname = "/" + String(currentInd) + ".pwd";
  deleteFile(getCurrentFileName().c_str());
  if (currentInd > 0) {
    currentInd -= 1;
  }
  renderPass();
  updateCurrentStateBle();
}
void onSubmitRename (AsyncQueue& asyncQueue, String type, int from, int to) {
  renameRecurse(type, from, to);
}
void onDeletePath(AsyncQueue& asyncQueue, String pathD) {

  char fName[120];
  strcpy(fName, pathD.c_str());
  if (String(fName).indexOf(".pwd") != -1) {

    filenames.erase(std::remove(filenames.begin(), filenames.end(), std::string(pathD.substring(1).c_str())), filenames.end());
  }
  if (String(fName).indexOf(".note") != -1) {

    notenames.erase(std::remove(notenames.begin(), notenames.end(), std::string(pathD.substring(1).c_str())), notenames.end());
  }
  if (String(fName).indexOf(".card") != -1) {

    cardnames.erase(std::remove(cardnames.begin(), cardnames.end(), std::string(pathD.substring(1).c_str())), cardnames.end());
  }
  deleteFile(fName);
  if (screenType == 1) {
    renderPass();
  }
  updateCurrentStateBle();
}
void onUpdateMeta (AsyncQueue& asyncQueue, String dataStr) {
  char fName[512];
  strcpy(fName, (dataStr.substring(11)).c_str());
  writeMeta(SD_MMC, fName);
  loadMetaData();
  renderPass();
}
void onRequestList(AsyncQueue& asyncQueue, String val) {

  if (isConnectedBle()) {

    fetchData(val);

  } else {
    emitDataServer(val);
  }
}
void onRequestNote(AsyncQueue& asyncQueue, String val) {
  String note = readFile(SD_MMC, val.c_str());
  if (isConnectedBle()) {
    fetchDataNote(note.substring(note.indexOf("\n") + 2));
  } else {
    emitDataServerNote(note.substring(note.indexOf("\n") + 1));
  }
}
void onSubmitNewCard(AsyncQueue& asyncQueue, String title, String cname, String number, String cexp, String cvc, String pin) {
  String newFileName = createNewCard(title, cname, number, cexp, cvc, pin);
  cardnames.push_back(std::string(newFileName.substring(1).c_str()));
  if (screenType == 1) {
    renderPass();
  }

  updateCurrentStateBle();

}
void onSubmitNewNote(AsyncQueue& asyncQueue, String title, String contents) {

  String newName = createNewNote(title, contents);

  notenames.push_back(std::string(title.substring(1).c_str()));
  size_t length = getFilenames().size();
  currentInd = length - 1;
  if (screenType == 1) {
    renderPass();
  }
  updateCurrentStateBle();
}
void onUpdatePwd(AsyncQueue& asyncQueue, String fileName, String nServiceName, String nLogin, String nPwdRule, String nPwd = "") {

  char fName[120];
  strcpy(fName, fileName.c_str());
  updatePwdData(SD_MMC, fName, nServiceName, nLogin, nPwdRule);
  if (nPwd != "") {
    addPwd(SD_MMC, fName, nPwd);
  }
}
void onUpdateCard(AsyncQueue& asyncQueue, String fileName, String title, String cname, String number, String cexp, String cvc, String pin) {

  char fName[120];
  strcpy(fName, fileName.c_str());
  updateCardData(SD_MMC, fName, title, cname, number, cexp, cvc, pin);

}
void onUpdateNote(AsyncQueue& asyncQueue, String fileName, String title, String contents) {

  char fName[120];
  strcpy(fName, fileName.c_str());
  updateNoteData(SD_MMC, fName, title, contents);

  if (isConnectedBle()) {
    reportReady();
  } else {
    emitReady();
  }


}
void onPartUpdateNote(AsyncQueue& asyncQueue, String fileName, String contents) {
  addNoteData(SD_MMC, fileName.c_str(), contents);
  if (isConnectedBle()) {
    reportReady();
  } else {
    emitReady();
  }
}
void onAllowConnection(AsyncQueue& asyncQueue) {
  allowConnection();
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  randomSeed(analogRead(0));
  Keyboard.begin();
  USB.begin();
  sd_init();
  loadMetaData();
  loadLocale(0);


  tft.init();
  tft.setRotation(-1);
  tft.fillScreen(THEME_BG_COLOR);

  sectionsMenu.setTheme(theme);
  sectionsMenu.setColor(THEME_FONT_COLOR, THEME_BG_COLOR);
  preferences.begin("passman", false);
  isBTKeyboardModeActive = preferences.getString("mode", "") == "bt";
  sectionsMenu.setIsBtMode(isBTKeyboardModeActive);
  String cachedTs = preferences.getString("ts", "");
  String formattedTime = ExtRTC.init(cachedTs);
  Keyboard.print(formattedTime);
  
  DateTime now = ExtRTC.now();

//  Keyboard.print(String(now.hour()) + " : " + String(now.minute()));
  preferences.end();

  #ifndef REV_ST7735
  digitalWrite(TFT_LEDA_PIN, 0);
  #endif
  LED.init();
  //
  

  bool pwdStringSizeAlignRequired = false;
  if (Config.getMaxPwdStringSize() != Config.getDefaultMaxPwdStringSize()) {
    preferences.begin("passman", false);
    int alignedMaxPwdStringSize = preferences.getString("alignedMaxPwdStringSize", "").toInt();
    preferences.end();
    if (!alignedMaxPwdStringSize != Config.getMaxPwdStringSize()) {
      preferences.putString("alignedMaxPwdStringSize", String(Config.getMaxPwdStringSize()));
      pwdStringSizeAlignRequired = true;
    }
  }

  scanDir(pwdStringSizeAlignRequired);
  sortFiles();
  root = getRoot();

  sectionsMenu.setLocale(locale);

  if (!isBTKeyboardModeActive) {
    if (autostartWifi) {
      startWebserver();
    }
  }
  
  toggleKeyboardMode(true);
  //
  String labels[4] = {LABEL_PASSWORDS, LABEL_RECENTS, LABEL_CREDIT_CARDS, LABEL_NOTES};
  sectionsMenu.setLabels(labels);
  sectionsMenu.render();
  #ifndef REV_ADKEYPAD
   button.attachLongPressStop(handleLongClick);
   button.attachDoubleClick(handleDoubleClick);
   button.attachMultiClick(handleMultiClick);
  button.attachClick(handleClick);
  #else
  btn1.attachClick(handleClick);
  #endif

  asyncQueue.onRequestMeta(onRequestMeta);
  asyncQueue.onSubmitNewPwd(onSubmitNewPwd);
  asyncQueue.onSubmitNewCard(onSubmitNewCard);
  asyncQueue.onSubmitNewNote(onSubmitNewNote);
  asyncQueue.onDeleteCurrent(onDeleteCurrent);
  asyncQueue.onSubmitRename(onSubmitRename);
  asyncQueue.onDeletePath(onDeletePath);
  asyncQueue.onUpdateMeta(onUpdateMeta);
  asyncQueue.onRequestList(onRequestList);
  asyncQueue.onRequestNote(onRequestNote);
  asyncQueue.onSubmitNewNote(onSubmitNewNote);
  asyncQueue.onUpdatePwd(onUpdatePwd);
  asyncQueue.onUpdateNote(onUpdateNote);
  asyncQueue.onUpdateCard(onUpdateCard);
  asyncQueue.onPartUpdateNote(onPartUpdateNote);
  asyncQueue.onAllowConnection(onAllowConnection);
  return;
}

void processPartUpdateRequest(std::string value) {
  char *rest = NULL;
  char contents[1024];
  strcpy(contents, value.c_str());
  char* pch = strtok_r(contents, "\n", &rest);
  String parsedInstruction = String(pch);
  pch = strtok_r(NULL, "\n", &rest);
  String parsedType = String(pch);
  if (parsedType == "note") {
    pch = strtok_r(NULL, "\n", &rest);
    String parsedFilename = String(pch);
    asyncQueue.submitPartUpdateNote(parsedFilename.c_str(), String(rest));
  }
}
void processDeleteRequest(std::string value) {
  char contents[512];
  strcpy(contents, value.c_str());
  char* pch = strtok(contents, "\n");
  String parsedInstruction = String(pch);
  pch = strtok(NULL, "\n");
  String parsedFilename = String(pch);
  asyncQueue.deletePath(parsedFilename);
  return;
}
void processUpdateSorting(std::string value) {
  char contents[512];
  strcpy(contents, value.c_str());
  char* pch = strtok(contents, "\n");
  pch = strtok(NULL, "\n");
  String parsedInstruction = String(pch);
  pch = strtok(NULL, "\n");
  //
  String parsedValue = String(pch);
  //              contents = "";
  //              char valueContents[512];
  strcpy(contents, parsedValue.c_str());
  char* pch1 = strtok(contents, "=");
  int parsedTo = std::stoi(pch1);
  pch1 = strtok(NULL, "=");
  int parsedFrom = std::stoi(pch1);
  asyncQueue.submitRename(parsedInstruction, parsedFrom, parsedTo);
  return;
}
void processSyncTime(String ts) {
  preferences.begin("passman");
  preferences.putString("ts", ts);
  ExtRTC.syncTime(ts);
  preferences.end();
  
}
void processCreateRequest(std::string value) {
  char *rest = NULL;
  char contents[1024];
  strcpy(contents, value.c_str());
  char* pch = strtok_r(contents, "\n", &rest);
  String parsedInstruction = String(pch);
  pch = strtok_r(NULL, "\n", &rest);
  String parsedType = String(pch);
  if (parsedType == "note") {
    pch = strtok_r(NULL, "\n", &rest);
    String parsedFilename = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedTitle = String(pch);
    if (parsedInstruction == "create") {
      asyncQueue.submitNewNote(parsedTitle, String(rest));
    } else if (parsedInstruction == "update") {
      asyncQueue.updateNote(parsedFilename, parsedTitle, String(rest));
    }
  } else if (parsedType == "card") {
    pch = strtok_r(NULL, "\n", &rest);
    String parsedFilename = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedTitle = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedName = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedNumber = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedExp = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedCVC = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedPIN = String(pch);
    if (parsedInstruction == "create") {
      asyncQueue.submitNewCard(parsedTitle, parsedName, parsedNumber, parsedExp, parsedCVC, parsedPIN);
    } else if (parsedInstruction == "update") {
      asyncQueue.updateCard("/1.card", parsedTitle, parsedName, parsedNumber, parsedExp, parsedCVC, parsedPIN);
    }

  } else {

    pch = strtok_r(NULL, "\n", &rest);
    String parsedFilename = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedService = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedLogin = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedPwdRule = String(pch);
    pch = strtok_r(NULL, "\n", &rest);
    String parsedPwd = String(pch);
    if (parsedService && parsedInstruction == "create") {
      asyncQueue.submitNewPwd(parsedService, parsedLogin, parsedPwdRule, parsedPwd);
    } else if (parsedService && parsedInstruction == "update") {
      asyncQueue.updatePwd(parsedFilename, parsedService, parsedLogin, parsedPwdRule, parsedPwd);
    }
  }
}

void renameRecurse (String renType, int from, int to) {
  char fromName[512];
  strcpy(fromName, ("/" + String(from) + "." + renType).c_str());
  char toName[512];
  strcpy(toName, ("/" + String(to) + "." + renType).c_str());
  char tempName[512];
  strcpy(tempName, ("/temp." + renType).c_str());
  renameFile(SD_MMC, fromName, tempName);
  if (from == to) {
    return;
  } else if (from > to) {
    for (int i = from - 1; i >= to; i--) {
      if ( std::find(getFilenames(renType).begin(), getFilenames(renType).end(), std::string((String(i) + "." + renType).c_str())) != getFilenames(renType).end() ) {
        char from1Name[512];
        strcpy(from1Name, ("/" + String(i) + "." + renType).c_str());
        char to1Name[512];
        strcpy(to1Name, ("/" + String(i + 1) + "." + renType).c_str());
        renameFile(SD_MMC, from1Name, to1Name);
      }
    }
  } else {

    for (int i = from + 1; i <= to; i++) {
      if ( std::find(getFilenames(renType).begin(), getFilenames(renType).end(), std::string((String(i) + "." + renType).c_str())) != getFilenames(renType).end() ) {
        char from1Name[512];
        strcpy(from1Name, ("/" + String(i) + "." + renType).c_str());
        char to1Name[512];
        strcpy(to1Name, ("/" + String(i - 1) + "." + renType).c_str());
        renameFile(SD_MMC, from1Name, to1Name);
      }
    }
  }
  renameFile(SD_MMC, tempName, toName);
}


// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 1000;

    unsigned long   test = 0;
bool isButtonPressed(int adVal, int targetMin, int targetMax) {
  if(adVal >= targetMin && adVal <= targetMax) {
  }
  return (adVal >= targetMin && adVal <= targetMax);
}
void loop() {
  #ifdef REV_ADKEYPAD
  int val = analogReadMilliVolts(ADC_PIN);
  Serial.println(val);
  if(test + 1000 < millis()){
    test = millis();
//    Keyboard.print(String(val));
    // 462 uarr
    // 1619 ->
    // 1047 darr
    // 0 <-
    // 2379 ent
  }
  btn1.tick(isButtonPressed(val, 1600, 1700)); // 1619->
  #else
  button.tick();
  #endif
  asyncQueue.tick();
  LED.tick();
  Render.tick(tft, theme);

  delay(5);
}
