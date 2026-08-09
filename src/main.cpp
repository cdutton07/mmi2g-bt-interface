#include <Arduino.h>

#include "app/AppManager.h"

AppManager appManager;

void setup() {
  appManager.begin();
}

void loop() {
  appManager.loop();
}