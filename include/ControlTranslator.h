#pragma once

#include <Arduino.h>

class ControlTranslator {
 public:
  void begin();
  void loop();
  void handleCommand(uint8_t mode, uint8_t command);

 private:
  bool initialized = false;
};
