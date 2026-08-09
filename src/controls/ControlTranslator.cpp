#include "ControlTranslator.h"

#include "../bt/BluetoothManager.h"

void ControlTranslator::begin() {
  if (initialized) return;

  Serial.println("Initializing control translation layer...");
  initialized = true;
}

void ControlTranslator::loop() {
  if (!initialized) return;
}

void ControlTranslator::handleCommand(uint8_t mode, uint8_t command) {
  if (!initialized) {
    begin();
  }

  BluetoothManager::instance().handleCommand(mode, command);
}
