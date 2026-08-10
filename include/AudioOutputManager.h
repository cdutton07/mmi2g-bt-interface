#pragma once

#include <Arduino.h>
#include <driver/i2s.h>

class AudioOutputManager {
 public:
  static AudioOutputManager& instance();

  void begin();
  void loop();
  const char* getStateString() const;
  void setMuted(bool muted);
  bool writeData(const uint8_t* data, size_t length);
  static void onStreamData(const uint8_t* data, uint32_t length);

 private:
  AudioOutputManager() = default;

  static AudioOutputManager* s_instance;
  bool initialized = false;
  bool muted = false;
  bool i2sConfigured = false;
};
