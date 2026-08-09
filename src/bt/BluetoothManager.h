#pragma once

#include <Arduino.h>
#include <BluetoothA2DPSink.h>

class BluetoothManager {
 public:
  static BluetoothManager& instance();

  void begin();
  void loop();
  void play();
  void pause();
  void nextTrack();
  void previousTrack();
  void setVolume(uint8_t volume);
  void handleCommand(uint8_t mode, uint8_t command);
  const char* getConnectionStateString() const;
  const char* getAudioStateString() const;

 private:
  BluetoothManager() = default;

  BluetoothA2DPSink a2dp_sink;
  bool initialized = false;
  bool playing = false;
  static BluetoothManager* s_instance;
  static void onConnectionStateChanged(esp_a2d_connection_state_t state, void* param);
  static void onAudioStateChanged(esp_a2d_audio_state_t state, void* param);
  static void onDataReceived();
};
