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
  void stop();
  void nextTrack();
  void previousTrack();
  void fastForward();
  void rewind();
  void setVolume(uint8_t volume);
  void handleCommand(uint8_t mode, uint8_t command);
  const char* getConnectionStateString() const;
  const char* getAudioStateString() const;
  const char* getSourceName() const;
  const char* getTitle() const;
  const char* getArtist() const;
  const char* getAlbum() const;
  const char* getPlaylistName() const;
  uint32_t getTrackLengthMs() const;
  uint32_t getElapsedMs() const;
  uint32_t getSongCount() const;
  uint32_t getPlaylistCount() const;
  uint8_t getPlaybackStatusCode() const;

 private:
  BluetoothManager() = default;

  struct MetadataState {
    String sourceName = "MMI2G-Adapter";
    String title = "Unknown Title";
    String artist = "Unknown Artist";
    String album;
    String playlistName;
    uint32_t trackLengthMs = 0;
    uint32_t elapsedBaseMs = 0;
    uint32_t elapsedCapturedAtMs = 0;
    uint32_t songCount = 1;
    uint32_t playlistCount = 1;
    bool playing = false;
    esp_avrc_playback_stat_t playbackState = ESP_AVRC_PLAYBACK_STOPPED;
  };

  BluetoothA2DPSink a2dp_sink;
  MetadataState metadata;
  bool initialized = false;
  static BluetoothManager* s_instance;
  static void onConnectionStateChanged(esp_a2d_connection_state_t state, void* param);
  static void onAudioStateChanged(esp_a2d_audio_state_t state, void* param);
  static void onDataReceived();
  static void onMetadata(uint8_t attr_id, const uint8_t* text);
  static void onPlaybackStatus(esp_avrc_playback_stat_t playback);
  static void onPlaybackPosition(uint32_t play_pos);

  void applyMetadata(uint8_t attr_id, const uint8_t* text);
  void applyPlaybackStatus(esp_avrc_playback_stat_t playback);
  void applyPlaybackPosition(uint32_t play_pos);
  void captureElapsedTime();
};
