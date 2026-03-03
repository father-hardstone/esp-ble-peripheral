#include <NimBLEDevice.h>

// Unique 128-bit UUIDs (custom, not Bluetooth SIG reserved)
#define SERVICE_UUID     "B2E1F0A1-4C3D-4E5F-A6B7-8C9D0E1F2A3B"   // main: read + notify + write
#define CHAR_UUID       "C4D5E6F7-1A2B-4C5D-9E8F-7A6B5C4D3E2F"   // tick + hello
#define WRITE_SERVICE_UUID "D1E2F3A4-5B6C-4D7E-8F90-1A2B3C4D5E6F" // separate service for writes only
#define WRITE_CHAR_UUID    "E2F3A4B5-6C7D-4E8F-9012-3A4B5C6D7E8F" // central writes here → ESP32

NimBLECharacteristic* pChar;           // main characteristic (notify/read)
NimBLECharacteristic* pWriteChar;      // write-only characteristic
bool deviceConnected = false;

// Human-readable BLE disconnect reason (common HCI/NimBLE codes)
static const char* disconnectReasonStr(int reason) {
  switch (reason) {
    case 19:   return "remote user terminated (19)";
    case 8:    return "connection timeout (8)";
    case 22:   return "link layer connection lost (22)";
    case 34:   return "connection timeout (34)";
    case 3:    return "connection rejected (3)";
    case 534:  return "phone/central closed or timeout (534)";
    default:   return nullptr;
  }
}

class MyServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
    deviceConnected = true;
    Serial.println("BLE client connected");
    Serial.flush();

    uint16_t connHandle = connInfo.getConnHandle();
    pServer->updateConnParams(connHandle, 24, 48, 0, 3200);  // max supervision timeout 32s (BLE spec limit)
  }
  void onDisconnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo, int reason) override {
    deviceConnected = false;
    const char* desc = disconnectReasonStr(reason);
    Serial.print("BLE client disconnected");
    if (desc) {
      Serial.print(" (");
      Serial.print(desc);
      Serial.println(") – advertising restarts");
    } else {
      Serial.print(" (reason ");
      Serial.print(reason);
      Serial.println(") – advertising restarts");
    }
    Serial.flush();
  }
};

class MyCharacteristicCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override {
    std::string value = pCharacteristic->getValue();
    size_t len = value.length();
    const char* label = (pCharacteristic == pWriteChar) ? "[RX write-service]" : "[RX]";
    Serial.print(label);
    Serial.print(" ");
    Serial.print(len);
    Serial.print(" byte(s): ");
    if (len == 0) {
      Serial.println("(empty)");
    } else {
      Serial.println(value.c_str());
      for (size_t i = 0; i < len && i < 64; i++) {
        uint8_t b = (uint8_t)value[i];
        if (b < 0x20 || b > 0x7e) {
          Serial.print("  hex: ");
          for (size_t j = 0; j < len && j < 32; j++)
            Serial.printf("%02X ", (uint8_t)value[j]);
          Serial.println();
          break;
        }
      }
    }
    Serial.flush();
  }
  void onRead(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override {
    Serial.println("Client read characteristic");
    Serial.flush();
  }
};

void setup() {
  Serial.begin(115200);
  delay(500);  // allow Serial to stabilize for debug output

  NimBLEDevice::init("Bilal-BLE-221Baker");

  NimBLEServer* pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  pServer->advertiseOnDisconnect(true);  // restart advertising when client disconnects

  NimBLEService* pService = pServer->createService(SERVICE_UUID);
  pChar = pService->createCharacteristic(CHAR_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
  pChar->setCallbacks(new MyCharacteristicCallbacks());
  pChar->setValue("Hello from ESP32");
  pService->start();

  // Separate service for writes only: central sends data here → ESP32 receives
  NimBLEService* pWriteService = pServer->createService(WRITE_SERVICE_UUID);
  pWriteChar = pWriteService->createCharacteristic(WRITE_CHAR_UUID, NIMBLE_PROPERTY::WRITE);
  pWriteChar->setCallbacks(new MyCharacteristicCallbacks());
  pWriteService->start();

  NimBLEAdvertising* pAdv = NimBLEDevice::getAdvertising();

  // Put device name in the MAIN advertising packet so it shows on scan (not "Unknown")
  NimBLEAdvertisementData adData;
  adData.setFlags(BLE_HS_ADV_F_BREDR_UNSUP | BLE_HS_ADV_F_DISC_GEN);
  adData.setName("Bilal-BLE-221Baker");
  pAdv->setAdvertisementData(adData);

  // Service UUIDs in scan response so both services are discoverable
  NimBLEAdvertisementData scanRespData;
  scanRespData.addServiceUUID(SERVICE_UUID);
  scanRespData.addServiceUUID(WRITE_SERVICE_UUID);
  pAdv->setScanResponseData(scanRespData);

  pAdv->setDiscoverableMode(BLE_GAP_DISC_MODE_GEN);
  pAdv->setConnectableMode(BLE_GAP_CONN_MODE_UND);
  pAdv->enableScanResponse(true);
  pAdv->start();

  Serial.println("BLE Peripheral started – scan for 'Bilal-BLE-221Baker'");
  Serial.println("Serial Monitor: 115200 baud. Connect/disconnect and writes will appear here.");
  Serial.println("To SEND data TO this ESP32 from nRF Connect:");
  Serial.println("  Option A: Main service – characteristic ...3E2F → Write.");
  Serial.println("  Option B: Write service – UUID ...5E6F, characteristic ...7E8F → Write.");
  Serial.println("  Use format: Byte array (hex). Examples to paste in nRF Connect:");
  Serial.println("    Hello       → 48 65 6C 6C 6F");
  Serial.println("    Test 123   → 54 65 73 74 20 31 32 33");
  Serial.println("    Hi ESP32   → 48 69 20 45 53 50 33 32");
  Serial.println("  Type in this terminal and press Enter to SEND that text to the phone (notify).");
  Serial.flush();
}

void loop() {
  // Send to central: type in Serial Monitor and press Enter
  if (Serial.available() && deviceConnected && pChar) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      pChar->setValue(line.c_str());
      pChar->notify();
      Serial.print("Sent to central: ");
      Serial.println(line);
      Serial.flush();
    }
  }

  if (deviceConnected && pChar) {
    static unsigned long lastNotify = 0;
    if (millis() - lastNotify > 30000) {  // 30 seconds between ticks
      lastNotify = millis();
      char msg[32];
      snprintf(msg, sizeof(msg), "ESP32 tick %lu", lastNotify);
      pChar->setValue(msg);
      pChar->notify();
      Serial.print("Sent: ");
      Serial.println(msg);
    }
  }
  delay(10);
}