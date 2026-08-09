#pragma once

#include <Arduino.h>

#include "../controls/ControlTranslator.h"

class AapEmulator {
 public:
  void begin();
  void loop();

 private:
  void processByte(uint8_t byte);
  void processFrame();
  void sendAck(uint8_t mode, uint8_t command);
  uint8_t checksum(uint8_t mode, uint8_t command) const;

  bool initialized = false;
  bool handshakeComplete = false;
  uint8_t frameBuffer[8] = {0};
  size_t frameIndex = 0;
  ControlTranslator translator;
};
