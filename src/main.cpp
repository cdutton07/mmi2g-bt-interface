#include <Arduino.h>

#include "AppManager.h"

AppManager appManager;

void setup() {
  appManager.begin();
}

void loop() {
  appManager.loop();
}