#include "AppManager.h"

#include "BluetoothManager.h"
#include "AudioOutputManager.h"
#include "AapEmulator.h"
#include "ControlTranslator.h"
#include "HardwarePins.h"

namespace {
  AudioOutputManager& audioOutputManager = AudioOutputManager::instance();
  AapEmulator aapEmulator;
  ControlTranslator controlTranslator;
}

void AppManager::begin() {
  Serial.begin(115200);
  delay(1000);

  pinMode(hardware_pins::kStatusLedPin, OUTPUT);
  digitalWrite(hardware_pins::kStatusLedPin, HIGH);

  Serial.println("ESP32 Audi Adapter starting...");

  audioOutputManager.begin();
  BluetoothManager::instance().begin();
  aapEmulator.begin();
  controlTranslator.begin();

  Serial.println("System initialized.");
}

void AppManager::loop() {
  BluetoothManager::instance().loop();
  aapEmulator.loop();
  controlTranslator.loop();
  audioOutputManager.loop();

  static uint32_t lastStatus = 0;
  static bool ledState = false;
  if (millis() - lastStatus > 5000) {
    lastStatus = millis();
    printStatus();
  }

  if (BluetoothManager::instance().getConnectionStateString() == "Connected") {
    if (BluetoothManager::instance().getAudioStateString() == "Started") {
      if (millis() % 1000 < 500) {
        if (!ledState) {
        ledState = true;
          digitalWrite(hardware_pins::kStatusLedPin, LOW);
        }
      } else if (ledState) {
        ledState = false;
        digitalWrite(hardware_pins::kStatusLedPin, HIGH);
      }
    } else {
      digitalWrite(hardware_pins::kStatusLedPin, HIGH);
    }
  } else {
    digitalWrite(hardware_pins::kStatusLedPin, LOW);
  }
}

void AppManager::printStatus() {
  Serial.print("BT: ");
  Serial.print(BluetoothManager::instance().getConnectionStateString());
  Serial.print("/");
  Serial.print(BluetoothManager::instance().getAudioStateString());
  Serial.print(" | Audio: ");
  Serial.println(audioOutputManager.getStateString());
}
