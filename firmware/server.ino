#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// Create an Event Source on /events
AsyncEventSource events("/events");

bool inited = false;
bool startedWifi = false;



void emitDataServerNote(String dataStr) {
  int chunkIndex = 0;
  while (dataStr.length() > chunkIndex) {
    String initLetter = "n";
    if (chunkIndex == 0) {
      initLetter = "N";
    }
    events.send(String(initLetter + "ote\n" + dataStr.substring(chunkIndex, chunkIndex + 100)+"\n").c_str(), "note", millis());
    chunkIndex += 100;
  }
}
void emitReady() {
    events.send("ready", "ready", millis());
}
void emitDataServerMeta() {
  String dataStr = getCurrentMetaString();
  events.send(String("meta\n" + dataStr).c_str(), "meta", millis());
};

void emitDataServer(String type) {
  String dataStr;
  int offset = 0;
  while (dataStr.indexOf("\n"+LIST_TERMINATION) == -1) {

    dataStr = getCommonDataString(type, offset);
    offset += 1;
    
    events.send(String(dataStr).c_str(), "list", millis());
  }
};

// Initialize LittleFS
void initLittleFS() {
  
  if (!SPIFFS.begin(true)) {
    Serial.print("error!");
    return;
  }
}

bool isWebserverRunning() {
  return startedWifi;
}
void stopWebserver(){
  WiFi.softAPdisconnect(false);
  LED.setOff();
  sectionsMenu.setWifiAPConfig("", "", "");
  startedWifi = false;
}

void startWebserver(){
  
  WiFi.softAP(wifiAPSSID, wifiAPPwd);
  Serial.print("AP IP: ");
  Serial.print(WiFi.softAPIP());
  LED.setRed();
  LED.setBlinking();
  sectionsMenu.setWifiAPConfig(wifiAPSSID, wifiAPPwd, String(WiFi.softAPIP().toString()));
  // Web Server Root URL
  startedWifi = true;
  if (inited) {
    return;
  }

  server.serveStatic("/", SPIFFS, "/").setDefaultFile("index.html");
  // Web Server Root URL
//  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
//    request->send(SPIFFS, "/index.html", "text/html");
//  });
  server.on("/sort", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
      bodyBuffer.replace(":", "=");
      processUpdateSorting(std::string(bodyBuffer.c_str(), bodyBuffer.length()));
    }
  });

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS, "/index.html", "text/html");
  });
  server.on("/list", HTTP_GET, [](AsyncWebServerRequest *request){
    
    const AsyncWebParameter* typeRaw = request->getParam("type");
    String type = typeRaw->value();
    asyncQueue.requestList(type.c_str());
    request->send(200, "text/plain", "ok");
  });

  server.on("/item", HTTP_DELETE, [](AsyncWebServerRequest *request) {
    if (request->hasParam("id")) {
      String id = request->getParam("id")->value();
      processDeleteRequest(("remove\n/" + id).c_str());
      request->send(200, "text/html", "ok");
    } else {
      request->send(400, "text/html", "Missing id parameter");
    }
  });
  server.on("/meta", HTTP_GET, [](AsyncWebServerRequest *request){
    asyncQueue.requestMeta();
    request->send(200, "text/plain", "ok");
  });
  server.on("/note", HTTP_GET, [](AsyncWebServerRequest *request){
    const AsyncWebParameter* idRaw = request->getParam("id");
    String id = idRaw->value();
    asyncQueue.requestNote(("/" + id).c_str());
    request->send(200, "text/plain", "ok");
  });
  server.on("/meta", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
        char contents[512];
        strcpy(contents, bodyBuffer.c_str());
        asyncQueue.updateMeta(String(contents));
    }
  });
  server.on("/synctime", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
        char contents[512];
        strcpy(contents, bodyBuffer.c_str());
        processSyncTime(String(contents));
    }
  });

  
  server.on("/create", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
      processCreateRequest(std::string(bodyBuffer.c_str(), bodyBuffer.length()));
    }
  });
  server.on("/update", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
      processCreateRequest(std::string(bodyBuffer.c_str(), bodyBuffer.length()));
    }
  });
  server.on("/partupdate", HTTP_POST, 
  [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "ok");
  },NULL,
  [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    static String bodyBuffer;
    if (index == 0) {
      bodyBuffer = "";
    }
    for (size_t i = 0; i < len; i++) {
      bodyBuffer += (char)data[i];
    }
    if (index + len == total) {
      processPartUpdateRequest(std::string(bodyBuffer.c_str(), bodyBuffer.length()));
    }
  });
  
  
  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "oops");
  });

  events.onConnect([](AsyncEventSourceClient *client){
    if(client->lastId()){
      Serial.printf("Client reconnected! Last message ID that it got is: %u\n", client->lastId());
    }
    LED.setOn();
//    ledBlink = false;
    // send event with message "hello!", id current millis
    // and set reconnect delay to 1 second
    client->send("hello!", NULL, millis(), 10000);
  });
  events.onDisconnect([](AsyncEventSourceClient *client){
    if(client->lastId()){
      Serial.printf("Client reconnected! Last message ID that it got is: %u\n", client->lastId());
    }
    LED.setModePrev();
//    ledBlink = false;
    // send event with message "hello!", id current millis
    // and set reconnect delay to 1 second
    client->send("hello!", NULL, millis(), 10000);
  });
  server.addHandler(&events);
  server.begin();
  
  initLittleFS();
  inited = true;
}
