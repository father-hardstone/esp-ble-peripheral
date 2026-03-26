#pragma once

#include <NimBLEDevice.h>

#include "protocol.h"

class BlePeripheral {
 public:
  BlePeripheral();
  void begin();
  void loop();

 private:
  void notifyJson(const String& json);
  String responseJson(const char* text);

  void handleConnect(NimBLEServer* server, NimBLEConnInfo& info);
  void handleDisconnect(NimBLEServer* server, NimBLEConnInfo& info, int reason);
  void handleWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& info);

  static const char* disconnectReasonStr(int reason);

  NimBLECharacteristic* mainChar_ = nullptr;
  NimBLECharacteristic* writeChar_ = nullptr;
  NimBLECharacteristic* sendChar_ = nullptr;

  bool connected_ = false;
  ProtocolDecoder decoder_;

  friend class BleServerCallbacks;
  friend class BleCharacteristicCallbacks;
};

