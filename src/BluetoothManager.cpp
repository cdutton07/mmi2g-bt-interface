#include "BluetoothManager.h"

#include <Arduino.h>

#include "AudioOutputManager.h"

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
  if (metadata.album.isEmpty()) {
    metadata.album = "Bluetooth Stream";
  }
  if (metadata.playlistName.isEmpty()) {
    metadata.playlistName = "Current Queue";
  }
  AudioOutputManager::instance().begin();

  a2dp_sink.set_on_connection_state_changed(onConnectionStateChanged);
  a2dp_sink.set_on_audio_state_changed(onAudioStateChanged);
  a2dp_sink.set_on_data_received(onDataReceived);
  a2dp_sink.set_avrc_metadata_callback(onMetadata);
  a2dp_sink.set_avrc_rn_playstatus_callback(onPlaybackStatus);
  a2dp_sink.set_avrc_rn_play_pos_callback(onPlaybackPosition, 1);
  a2dp_sink.set_stream_reader(AudioOutputManager::onStreamData, false);
  a2dp_sink.set_auto_reconnect(true, 3);
  a2dp_sink.start("Audi BT Adapter", true);

  initialized = true;
}

void BluetoothManager::loop() {
  if (!initialized) return;
}

void BluetoothManager::play() {
  if (initialized) {
    a2dp_sink.play();
  }
}

void BluetoothManager::pause() {
  if (initialized) {
    a2dp_sink.pause();
  }
}

void BluetoothManager::stop() {
  if (initialized) {
    a2dp_sink.stop();
  }
}

void BluetoothManager::nextTrack() {
  if (initialized) a2dp_sink.next();
}

void BluetoothManager::previousTrack() {
  if (initialized) a2dp_sink.previous();
}

void BluetoothManager::fastForward() {
  if (initialized) a2dp_sink.fast_forward();
}

void BluetoothManager::rewind() {
  if (initialized) a2dp_sink.rewind();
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

const char* BluetoothManager::getSourceName() const {
  return metadata.sourceName.c_str();
}

const char* BluetoothManager::getTitle() const {
  return metadata.title.c_str();
}

const char* BluetoothManager::getArtist() const {
  return metadata.artist.c_str();
}

const char* BluetoothManager::getAlbum() const {
  return metadata.album.isEmpty() ? "None" : metadata.album.c_str();
}

const char* BluetoothManager::getPlaylistName() const {
  return metadata.playlistName.isEmpty() ? "Current Queue" : metadata.playlistName.c_str();
}

uint32_t BluetoothManager::getTrackLengthMs() const {
  return metadata.trackLengthMs;
}

uint32_t BluetoothManager::getElapsedMs() const {
  if (!metadata.playing) {
    return metadata.elapsedBaseMs;
  }

  const uint32_t now = millis();
  const uint32_t elapsed = metadata.elapsedBaseMs + (now - metadata.elapsedCapturedAtMs);
  if (metadata.trackLengthMs > 0 && elapsed > metadata.trackLengthMs) {
    return metadata.trackLengthMs;
  }
  return elapsed;
}

uint32_t BluetoothManager::getSongCount() const {
  return metadata.songCount;
}

uint32_t BluetoothManager::getPlaylistCount() const {
  return metadata.playlistCount;
}

uint8_t BluetoothManager::getPlaybackStatusCode() const {
  switch (metadata.playbackState) {
    case ESP_AVRC_PLAYBACK_PLAYING:
      return 0x01;
    case ESP_AVRC_PLAYBACK_PAUSED:
    case ESP_AVRC_PLAYBACK_FWD_SEEK:
    case ESP_AVRC_PLAYBACK_REV_SEEK:
      return 0x02;
    case ESP_AVRC_PLAYBACK_STOPPED:
    case ESP_AVRC_PLAYBACK_ERROR:
    default:
      return 0x00;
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

void BluetoothManager::onMetadata(uint8_t attr_id, const uint8_t* text) {
  instance().applyMetadata(attr_id, text);
}

void BluetoothManager::onPlaybackStatus(esp_avrc_playback_stat_t playback) {
  instance().applyPlaybackStatus(playback);
}

void BluetoothManager::onPlaybackPosition(uint32_t play_pos) {
  instance().applyPlaybackPosition(play_pos);
}

void BluetoothManager::applyMetadata(uint8_t attr_id, const uint8_t* text) {
  const char* value = reinterpret_cast<const char*>(text);
  if (value == nullptr) {
    return;
  }

  if (value[0] == '\0') {
    return;
  }

  switch (attr_id) {
    case ESP_AVRC_MD_ATTR_TITLE:
      metadata.title = value;
      break;
    case ESP_AVRC_MD_ATTR_ARTIST:
      metadata.artist = value;
      break;
    case ESP_AVRC_MD_ATTR_ALBUM:
      metadata.album = value;
      break;
    case ESP_AVRC_MD_ATTR_GENRE:
      metadata.playlistName = value;
      break;
    case ESP_AVRC_MD_ATTR_PLAYING_TIME:
      metadata.trackLengthMs = static_cast<uint32_t>(strtoul(value, nullptr, 10));
      break;
    case ESP_AVRC_MD_ATTR_TRACK_NUM:
      {
        const uint32_t trackNumber = static_cast<uint32_t>(strtoul(value, nullptr, 10));
        if (trackNumber > metadata.songCount) {
          metadata.songCount = trackNumber;
        }
      }
      break;
    default:
      break;
  }

  if (metadata.album.isEmpty()) {
    metadata.album = String("Album from ") + (metadata.artist.isEmpty() ? "Bluetooth" : metadata.artist);
  }
  if (metadata.playlistName.isEmpty()) {
    metadata.playlistName = metadata.album;
  }
}

void BluetoothManager::captureElapsedTime() {
  metadata.elapsedBaseMs = getElapsedMs();
  metadata.elapsedCapturedAtMs = millis();
}

void BluetoothManager::applyPlaybackStatus(esp_avrc_playback_stat_t playback) {
  captureElapsedTime();
  metadata.playbackState = playback;
  metadata.playing = playback == ESP_AVRC_PLAYBACK_PLAYING;
  if (playback == ESP_AVRC_PLAYBACK_STOPPED || playback == ESP_AVRC_PLAYBACK_ERROR) {
    metadata.elapsedBaseMs = 0;
    metadata.elapsedCapturedAtMs = millis();
  }
}

void BluetoothManager::applyPlaybackPosition(uint32_t play_pos) {
  metadata.elapsedBaseMs = play_pos;
  metadata.elapsedCapturedAtMs = millis();
}
