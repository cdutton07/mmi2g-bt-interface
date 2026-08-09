#include "BluetoothManager.h"

#include <Arduino.h>

#include "../audio/AudioOutputManager.h"

namespace {
volatile esp_a2d_connection_state_t g_connection_state = ESP_A2D_CONNECTION_STATE_DISCONNECTED;
volatile esp_a2d_audio_state_t g_audio_state = ESP_A2D_AUDIO_STATE_STOPPED;
}

BluetoothManager* BluetoothManager::s_instance = nullptr;

BluetoothManager& BluetoothManager::instance() {
  if (s_instance == nullptr) {
    s_instance = new BluetoothManager();
  }
  return *s_instance;
}

void BluetoothManager::begin() {
  if (initialized) return;

  Serial.println("Initializing Bluetooth A2DP sink...");
  AudioOutputManager::instance().begin();

  a2dp_sink.set_on_connection_state_changed(onConnectionStateChanged);
  a2dp_sink.set_on_audio_state_changed(onAudioStateChanged);
  a2dp_sink.set_on_data_received(onDataReceived);
  a2dp_sink.set_stream_reader(AudioOutputManager::onStreamData, false);
  a2dp_sink.set_auto_reconnect(true, 3);
  a2dp_sink.start("MMI2G-Adapter", true);

  initialized = true;
}

void BluetoothManager::loop() {
  if (!initialized) return;
}

void BluetoothManager::play() {
  if (initialized) {
    a2dp_sink.play();
    playing = true;
  }
}

void BluetoothManager::pause() {
  if (initialized) {
    a2dp_sink.pause();
    playing = false;
  }
}

void BluetoothManager::nextTrack() {
  if (initialized) a2dp_sink.next();
}

void BluetoothManager::previousTrack() {
  if (initialized) a2dp_sink.previous();
}

void BluetoothManager::setVolume(uint8_t volume) {
  if (initialized) {
    a2dp_sink.set_volume(volume);
  }
}

void BluetoothManager::handleCommand(uint8_t mode, uint8_t command) {
  switch (mode) {
    case 0x02:
      switch (command) {
        case 0x01:
          play();
          break;
        case 0x02:
          nextTrack();
          break;
        case 0x03:
          previousTrack();
          break;
        case 0x04:
          setVolume(110);
          break;
        case 0x05:
          setVolume(30);
          break;
        default:
          break;
      }
      break;
    case 0x04:
      if (command == 0x01) {
        pause();
      }
      break;
    default:
      break;
  }
}

const char* BluetoothManager::getConnectionStateString() const {
  switch (g_connection_state) {
    case ESP_A2D_CONNECTION_STATE_DISCONNECTED:
      return "Disconnected";
    case ESP_A2D_CONNECTION_STATE_CONNECTING:
      return "Connecting";
    case ESP_A2D_CONNECTION_STATE_CONNECTED:
      return "Connected";
    case ESP_A2D_CONNECTION_STATE_DISCONNECTING:
      return "Disconnecting";
    default:
      return "Unknown";
  }
}

const char* BluetoothManager::getAudioStateString() const {
  switch (g_audio_state) {
    case ESP_A2D_AUDIO_STATE_STARTED:
      return "Started";
    case ESP_A2D_AUDIO_STATE_STOPPED:
      return "Stopped";
    case ESP_A2D_AUDIO_STATE_REMOTE_SUSPEND:
      return "RemoteSuspend";
    default:
      return "Unknown";
  }
}

void BluetoothManager::onConnectionStateChanged(esp_a2d_connection_state_t state, void* param) {
  (void)param;
  g_connection_state = state;
  Serial.print("A2DP connection state: ");
  Serial.println(state);
}

void BluetoothManager::onAudioStateChanged(esp_a2d_audio_state_t state, void* param) {
  (void)param;
  g_audio_state = state;
  Serial.print("A2DP audio state: ");
  Serial.println(state);
}

void BluetoothManager::onDataReceived() {
  Serial.println("A2DP data callback received");
}
