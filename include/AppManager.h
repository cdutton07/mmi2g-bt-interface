#pragma once

#include <Arduino.h>

class AppManager {
 public:
  void begin();
  void loop();

 private:
  void printStatus();
};
