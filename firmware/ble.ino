
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "Led.h";

#define SERVICE_UUID_SELF        "6fe56dde-8e9b-45c5-96ee-7c8aea360a94" // Custom Service UUID
#define CHARACTERISTIC_UUID "46017b0a-60bd-4d8d-9fd9-22d15de3ae0f" // Custom Characteristic UUID
BLEService *pService;
BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
bool deviceAllowed = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        deviceAllowed = false;
        handleIncomingBLERequest();
        Serial.println("Device Connected");
    };

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        deviceAllowed = false;
        Serial.println("Device Disconnected");
        pServer->startAdvertising(); // Restart advertising
    }

};

bool isConnected() {
  return deviceConnected;
};
bool isConnectedBle() {
  return deviceConnected;
};

void allowConnection() {
  deviceAllowed = true;
  String dataStr;
  int offset = 0;
  pCharacteristic->setValue(String("allowed").c_str());
  pCharacteristic->notify();

};

void fetchData(String type) {
  String dataStr;
  int offset = 0;
  while (dataStr.indexOf("\n"+LIST_TERMINATION) == -1) {

    dataStr = getCommonDataString(type, offset);
    offset += 1;
    pCharacteristic->setValue(String(dataStr).c_str());
    pCharacteristic->notify();
  }

};

void fetchDataNote(String dataStr) {
  int chunkIndex = 0;
  while (dataStr.length() > chunkIndex) {
    pCharacteristic->setValue(String("note\n" + dataStr.substring(chunkIndex, chunkIndex + 100)).c_str());
    chunkIndex += 100;
    pCharacteristic->notify();
  }

};

void sendMeta() {
  
            String dataStr = getCurrentMetaString();
            pCharacteristic->setValue(String("meta\n" + dataStr).c_str());
            pCharacteristic->notify();
}
void reportReady() {
  
              pCharacteristic->setValue(String("ready").c_str());
              pCharacteristic->notify();
}
void updateCurrentStateBle() {
  if(!deviceConnected) {

    return;
  }
    String dataStr = getCurrentDataString();
    pCharacteristic->setValue(String(dataStr).c_str());
    pCharacteristic->notify();
}

class MyCharacteristicCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* onCharacteristic) {
        if(!deviceAllowed){
          return;
        }
        String arduinoStr = onCharacteristic->getValue();
        std::string value = std::string(arduinoStr.c_str(), arduinoStr.length());
        if (value.length() > 0) {
          if (value == "requestmeta") {            
            asyncQueue.requestMeta();
            return;
          }
          if (value == "requestlist_pwd" || value == "requestlist_card" || value == "requestlist_note") {
//            fetchData(value.replace(0, 12,"").c_str());
            asyncQueue.requestList(value.replace(0, 12,"").c_str());
            return;
          }
          if (value.find("requestnote") == 0) {
            asyncQueue.requestNote(value.replace(0, 12,"").c_str());
            return;
          }
          if (value == "request") {
            String dataStr = getCurrentDataString();
            pCharacteristic->setValue(String(dataStr).c_str());
            pCharacteristic->notify();
            return;
          }
          if (value.find("synctime_") == 0) {
            processSyncTime(String(value.c_str()).substring(9));
       
            return;
          }
          if (value.find("remove_") == 0) {
            if(value == ("remove_" + getCurrentDataString()).c_str()) {
              asyncQueue.deleteCurrent();
            }
            return;
          }
          if (value.find("remove") == 0) {
            processDeleteRequest(value);
            return;
          }
          if (value.find("updatemeta") == 0) {
              char contents[512];
              strcpy(contents, value.c_str());
              asyncQueue.updateMeta(String(contents));
            return;
          }
          if (value.find("updatesorting") == 0) {
            processUpdateSorting(value);
            return;
          }
          if (value.find("partupdate") == 0) {
            processPartUpdateRequest(value);
          }
          if (value.find("create") == 0 || value.find("update") == 0) {
            processCreateRequest(value);
          }
        }
    }
};

bool isBLERunning() {
  return BLEDevice::getInitialized();
}
void setupBLEServer() {
  
    BLEDevice::init("PassMan"); // Name of the device
    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());
    pService = pServer->createService(SERVICE_UUID_SELF);
    pCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID,
                        BLECharacteristic::PROPERTY_READ   |
                        BLECharacteristic::PROPERTY_WRITE  |
                        BLECharacteristic::PROPERTY_NOTIFY |
                        BLECharacteristic::PROPERTY_INDICATE
                      );
    pCharacteristic->addDescriptor(new BLE2902());
    pCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

    pService->start();
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID_SELF);
    pAdvertising->setScanResponse(false);
    pAdvertising->setMinPreferred(0x0);  // set value to 0x00 to not advertise this parameter
    BLEDevice::startAdvertising();
    LED.setCyan();
    LED.setBlinking();
    Serial.println("Waiting for a client connection...");
}

void stopBLEServer() {//2026-12-09T14:14:20.513Z14 : 14
    BLEDevice::stopAdvertising();
    BLEDevice::deinit();
    LED.setOff();
    pService->stop();

}
