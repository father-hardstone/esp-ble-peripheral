#include "ble_peripheral.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "ble_ids.h"

namespace {
BlePeripheral* g_self = nullptr;
}

class BleServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* server, NimBLEConnInfo& info) override {
    if (g_self) g_self->handleConnect(server, info);
  }
  void onDisconnect(NimBLEServer* server, NimBLEConnInfo& info, int reason) override {
    if (g_self) g_self->handleDisconnect(server, info, reason);
  }
};

class BleCharacteristicCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& info) override {
    if (g_self) g_self->handleWrite(characteristic, info);
  }
  void onRead(NimBLECharacteristic* characteristic, NimBLEConnInfo& info) override {
    Serial.println("Client read characteristic (current value returned)");
    Serial.flush();
  }
};

BlePeripheral::BlePeripheral() {
  g_self = this;
}

String BlePeripheral::responseJson(const char* text) {
  JsonDocument resp;
  resp["response"] = text;
  String out;
  serializeJson(resp, out);
  return out;
}

void BlePeripheral::notifyJson(const String& json) {
  if (!connected_ || !sendChar_) return;
  sendChar_->setValue(json.c_str());
  sendChar_->notify();
}

const char* BlePeripheral::disconnectReasonStr(int reason) {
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

void BlePeripheral::handleConnect(NimBLEServer* server, NimBLEConnInfo& info) {
  connected_ = true;
  Serial.println("BLE client connected");
  Serial.flush();

  // Connection initialization message (ESP32 -> phone)
  notifyJson(responseJson("hello from esp32"));

  // Negotiated ATT MTU (actual max payload is MTU-3 for notifications/writes).
  uint16_t mtu = info.getMTU();
  Serial.print("Negotiated MTU: ");
  Serial.println(mtu);
  Serial.print("Max notify/write payload: ");
  Serial.println((mtu > 3) ? (mtu - 3) : 0);
  Serial.flush();

  uint16_t connHandle = info.getConnHandle();
  server->updateConnParams(connHandle, 24, 48, 0, 3200);
}

void BlePeripheral::handleDisconnect(NimBLEServer* /*server*/, NimBLEConnInfo& /*info*/, int reason) {
  connected_ = false;
  decoder_.reset();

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

void BlePeripheral::handleWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& /*info*/) {
  std::string value = characteristic->getValue();
  size_t len = value.length();
  const char* label = (characteristic == writeChar_) ? "[RX write-service]" : "[RX]";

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
        for (size_t j = 0; j < len && j < 32; j++) Serial.printf("%02X ", (uint8_t)value[j]);
        Serial.println();
        break;
      }
    }
  }
  Serial.flush();

  // Parse incoming JSON frame.
  String payload = String(value.c_str());
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) return;

  // Be tolerant of types from the app (int/long/bool/string).
  if (!doc["msg"].is<String>()) return;

  // If s/e are missing, default to 0.
  int sFlag = 0;
  int eFlag = 0;
  if (!doc["s"].isNull()) sFlag = doc["s"].as<int>();
  if (!doc["e"].isNull()) eFlag = doc["e"].as<int>();

  String msgHex = doc["msg"].as<String>();

  String outJson;
  if (decoder_.onFrame(msgHex, sFlag, eFlag, outJson)) {
    // End-of-stream ACK only.
    notifyJson(outJson);
    if (mainChar_) mainChar_->setValue(outJson.c_str());
  }
}

void BlePeripheral::begin() {
  Serial.begin(115200);
  delay(500);

  NimBLEDevice::init(kDeviceName);

  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(new BleServerCallbacks());
  server->advertiseOnDisconnect(true);

  // Main service: READ+WRITE (no notifications)
  NimBLEService* mainService = server->createService(SERVICE_UUID);
  mainChar_ = mainService->createCharacteristic(CHAR_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
  mainChar_->setCallbacks(new BleCharacteristicCallbacks());
  mainChar_->setValue("{\"response\":\"Hello from ESP32\"}");
  mainService->start();

  // Write-only service
  NimBLEService* writeService = server->createService(WRITE_SERVICE_UUID);
  writeChar_ = writeService->createCharacteristic(WRITE_CHAR_UUID, NIMBLE_PROPERTY::WRITE);
  writeChar_->setCallbacks(new BleCharacteristicCallbacks());
  writeService->start();

  // Send service: notify-only (ESP32 -> phone)
  NimBLEService* sendService = server->createService(SEND_SERVICE_UUID);
  sendChar_ = sendService->createCharacteristic(SEND_CHAR_UUID, NIMBLE_PROPERTY::NOTIFY);
  sendService->start();

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();

  NimBLEAdvertisementData adData;
  adData.setFlags(BLE_HS_ADV_F_BREDR_UNSUP | BLE_HS_ADV_F_DISC_GEN);
  adData.setName(kDeviceName);
  adv->setAdvertisementData(adData);

  NimBLEAdvertisementData scanRespData;
  scanRespData.addServiceUUID(SERVICE_UUID);
  scanRespData.addServiceUUID(WRITE_SERVICE_UUID);
  scanRespData.addServiceUUID(SEND_SERVICE_UUID);
  adv->setScanResponseData(scanRespData);

  adv->setDiscoverableMode(BLE_GAP_DISC_MODE_GEN);
  adv->setConnectableMode(BLE_GAP_CONN_MODE_UND);
  adv->enableScanResponse(true);
  adv->start();

  Serial.print("BLE Peripheral started – scan for '");
  Serial.print(kDeviceName);
  Serial.println("'");
  Serial.flush();
}

void BlePeripheral::loop() {
  delay(10);
}

