#pragma once

#include <Arduino.h>

#include "ControlTranslator.h"

class AapEmulator {
 public:
  void begin();
  void loop();

 private:
  enum class ParseState {
    WaitHeader0,
    WaitHeader1,
    WaitLength,
    ReadPayload,
    ReadChecksum,
  };

  uint8_t echo[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00};

  void processByte(uint8_t byte);
  void processFrame();
  void handleMode0(const uint8_t* payload, size_t payloadLength);
  void handleMode4(const uint8_t* payload, size_t payloadLength);
  void sendFrame(uint8_t mode, uint16_t command, const uint8_t* payload, size_t payloadLength);
  void sendTextResponse(uint8_t mode, uint16_t command, const char* text);
  void sendU32Response(uint8_t mode, uint16_t command, uint32_t value);
  void sendPlaybackResponse(uint8_t mode, uint16_t command);
  void sendModeStatus();
  uint8_t checksum(const uint8_t* data, size_t length) const;

  bool initialized = false;
  bool handshakeComplete = false;
  bool pollingEnabled = false;
  uint8_t currentMode = 0x04;
  ParseState parseState = ParseState::WaitHeader0;
  uint8_t frameBuffer[96] = {0};
  size_t frameIndex = 0;
  size_t payloadLength = 0;
  uint32_t lastPollAtMs = 0;
  ControlTranslator translator;
};
