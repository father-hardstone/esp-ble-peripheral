#include <Arduino.h>

#include "ble_peripheral.h"

static BlePeripheral g_ble;

void setup() {
  g_ble.begin();
}

void loop() {
  g_ble.loop();
}