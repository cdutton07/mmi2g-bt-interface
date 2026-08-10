#include "AapEmulator.h"

#include <HardwareSerial.h>
#include <cstring>

#include "BluetoothManager.h"
#include "HardwarePins.h"

namespace {
constexpr uint8_t kHeader0 = 0xFF;
constexpr uint8_t kHeader1 = 0x55;
constexpr uint32_t kPollIntervalMs = 500;

uint16_t makeCommand(uint8_t command0, uint8_t command1) {
  return static_cast<uint16_t>((static_cast<uint16_t>(command0) << 8) | command1);
}
}

void AapEmulator::begin() {
  if (initialized) return;

  Serial.println("Initializing AAP/UART emulation...");
  pinMode(hardware_pins::kAccessoryDetectPin, INPUT);
  Serial2.begin(19200, SERIAL_8N1, hardware_pins::kUartRxPin, hardware_pins::kUartTxPin);
  translator.begin();
  initialized = true;
}

void AapEmulator::loop() {
  if (!initialized) return;

  if (pollingEnabled && currentMode == 0x04 && millis() - lastPollAtMs >= kPollIntervalMs) {
    lastPollAtMs = millis();
    sendU32Response(0x04, 0x0027, BluetoothManager::instance().getElapsedMs());
  }

  while (Serial2.available()) {
    processByte(static_cast<uint8_t>(Serial2.read()));
  }
}

void AapEmulator::processByte(uint8_t byte) {
  switch (parseState) {
    case ParseState::WaitHeader0:
      if (byte == kHeader0) {
        parseState = ParseState::WaitHeader1;
      }
      break;
    case ParseState::WaitHeader1:
      if (byte == kHeader1) {
        parseState = ParseState::WaitLength;
      } else {
        parseState = ParseState::WaitHeader0;
      }
      break;
    case ParseState::WaitLength:
      payloadLength = byte;
      frameIndex = 0;
      if (payloadLength == 0 || payloadLength > sizeof(frameBuffer)) {
        parseState = ParseState::WaitHeader0;
      } else {
        parseState = ParseState::ReadPayload;
      }
      break;
    case ParseState::ReadPayload:
      frameBuffer[frameIndex++] = byte;
      if (frameIndex >= payloadLength) {
        parseState = ParseState::ReadChecksum;
      }
      break;
    case ParseState::ReadChecksum:
      frameBuffer[payloadLength] = byte;
      processFrame();
      parseState = ParseState::WaitHeader0;
      frameIndex = 0;
      payloadLength = 0;
      break;
  }
}

void AapEmulator::processFrame() {
  if (payloadLength < 3) {
    return;
  }

  if (checksum(frameBuffer, payloadLength + 1) != 0) {
    Serial.println("AAP frame checksum mismatch");
    return;
  }

  const uint8_t mode = frameBuffer[0];
  const uint16_t command = makeCommand(frameBuffer[1], frameBuffer[2]);
  const uint8_t* params = &frameBuffer[3];
  const size_t paramsLength = payloadLength - 3;

  if (!handshakeComplete && mode == 0x00) {
    handshakeComplete = true;
  }

  switch (mode) {
    case 0x00:
      handleMode0(params, paramsLength);
      break;
    case 0x02:
      translator.handleCommand(mode, static_cast<uint8_t>(command & 0xFF));
      sendPlaybackResponse(mode, static_cast<uint16_t>(command + 1));
      break;
    case 0x03:
      sendModeStatus();
      break;
    case 0x04:
      handleMode4(params, paramsLength);
      break;
    default:
      Serial.print("Unsupported AAP mode: ");
      Serial.println(mode, HEX);
      break;
  }

  Serial.print("AAP command received: mode=");
  Serial.print(mode, HEX);
  Serial.print(" command=");
  Serial.println(command, HEX);
}

void AapEmulator::handleMode0(const uint8_t* payload, size_t payloadLength) {
  if (payloadLength == 0) {
    sendModeStatus();
    return;
  }

  const uint8_t command0 = payload[0];
  const uint8_t command1 = payloadLength > 1 ? payload[1] : 0x00;

  if (command0 == 0x01 && command1 == 0x04) {
    currentMode = 0x04;
    sendModeStatus();
    return;
  }

  if (command0 == 0x01 && command1 == 0x02) {
    currentMode = 0x02;
    sendModeStatus();
    return;
  }

  if (command0 == 0x03) {
    sendModeStatus();
    return;
  }

  if (command0 == 0x04 && payloadLength > 1) {
    currentMode = command1;
    sendModeStatus();
    return;
  }

  sendPlaybackResponse(0x00, 0x0001);
}

void AapEmulator::handleMode4(const uint8_t* payload, size_t payloadLength) {
  if (payloadLength < 2) {
    return;
  }

  const uint16_t command = makeCommand(payload[0], payload[1]);
  const uint8_t* params = payloadLength > 2 ? &payload[2] : nullptr;
  const size_t paramsLength = payloadLength > 2 ? payloadLength - 2 : 0;

  switch (command) {
    case 0x0002:
      sendFrame(0x04, 0x0003, echo, sizeof(echo));
      break;
    case 0x0014:
      sendTextResponse(0x04, 0x0015, BluetoothManager::instance().getSourceName());
      break;
    case 0x001C: {
      const uint32_t trackLength = BluetoothManager::instance().getTrackLengthMs();
      const uint32_t elapsed = BluetoothManager::instance().getElapsedMs();
      uint8_t response[9] = {0};
      response[0] = static_cast<uint8_t>((trackLength >> 24) & 0xFF);
      response[1] = static_cast<uint8_t>((trackLength >> 16) & 0xFF);
      response[2] = static_cast<uint8_t>((trackLength >> 8) & 0xFF);
      response[3] = static_cast<uint8_t>(trackLength & 0xFF);
      response[4] = static_cast<uint8_t>((elapsed >> 24) & 0xFF);
      response[5] = static_cast<uint8_t>((elapsed >> 16) & 0xFF);
      response[6] = static_cast<uint8_t>((elapsed >> 8) & 0xFF);
      response[7] = static_cast<uint8_t>(elapsed & 0xFF);
      response[8] = BluetoothManager::instance().getPlaybackStatusCode();
      sendFrame(0x04, 0x001D, response, sizeof(response));
      break;
    }
    case 0x001E:
      sendU32Response(0x04, 0x001F, 0);
      break;
    case 0x0020:
      sendTextResponse(0x04, 0x0021, BluetoothManager::instance().getTitle());
      break;
    case 0x0022:
      sendTextResponse(0x04, 0x0023, BluetoothManager::instance().getArtist());
      break;
    case 0x0024:
      sendTextResponse(0x04, 0x0025, BluetoothManager::instance().getAlbum());
      break;
    case 0x0026:
      pollingEnabled = paramsLength > 0 && params[0] != 0x00;
      lastPollAtMs = millis();
      sendU32Response(0x04, 0x0027, BluetoothManager::instance().getElapsedMs());
      break;
    case 0x0029:
      if (paramsLength > 0) {
        switch (params[0]) {
          case 0x01:
            BluetoothManager::instance().play();
            break;
          case 0x02:
            BluetoothManager::instance().pause();
            break;
          case 0x03:
            BluetoothManager::instance().nextTrack();
            break;
          case 0x04:
            BluetoothManager::instance().previousTrack();
            break;
          case 0x05:
            BluetoothManager::instance().fastForward();
            break;
          case 0x06:
            BluetoothManager::instance().rewind();
            break;
          case 0x07:
            BluetoothManager::instance().stop();
            break;
          default:
            break;
        }
      }
      sendPlaybackResponse(0x04, 0x002A);
      break;
    case 0x002C:
      sendU32Response(0x04, 0x002D, 0);
      break;
    case 0x002F:
      sendU32Response(0x04, 0x0030, 0);
      break;
    case 0x0035:
      sendU32Response(0x04, 0x0036, BluetoothManager::instance().getSongCount());
      break;
    case 0x0018:
      sendU32Response(0x04, 0x0019, BluetoothManager::instance().getPlaylistCount());
      break;
    case 0x001A:
      sendTextResponse(0x04, 0x001B, BluetoothManager::instance().getPlaylistName());
      break;
    default:
      Serial.print("Unhandled mode 4 command: 0x");
      Serial.println(command, HEX);
      break;
  }
}

void AapEmulator::sendFrame(uint8_t mode, uint16_t command, const uint8_t* payload, size_t payloadLength) {
  const size_t responseLength = 3 + payloadLength;
  if (responseLength + 2 > sizeof(frameBuffer)) {
    return;
  }

  uint8_t response[2 + 1 + 96 + 1] = {0};
  response[0] = kHeader0;
  response[1] = kHeader1;
  response[2] = static_cast<uint8_t>(responseLength);
  response[3] = mode;
  response[4] = static_cast<uint8_t>((command >> 8) & 0xFF);
  response[5] = static_cast<uint8_t>(command & 0xFF);
  for (size_t index = 0; index < payloadLength; ++index) {
    response[6 + index] = payload[index];
  }

  const uint8_t checksumValue = checksum(&response[2], responseLength + 1);
  response[6 + payloadLength] = checksumValue;
  Serial2.write(response, 7 + payloadLength);
}

void AapEmulator::sendTextResponse(uint8_t mode, uint16_t command, const char* text) {
  const size_t textLength = text == nullptr ? 0 : strlen(text);
  uint8_t payload[64] = {0};
  const size_t copyLength = textLength < (sizeof(payload) - 1) ? textLength : (sizeof(payload) - 1);
  if (copyLength > 0) {
    memcpy(payload, text, copyLength);
  }
  payload[copyLength] = 0x00;
  sendFrame(mode, command, payload, copyLength + 1);
}

void AapEmulator::sendU32Response(uint8_t mode, uint16_t command, uint32_t value) {
  uint8_t payload[4] = {
      static_cast<uint8_t>((value >> 24) & 0xFF),
      static_cast<uint8_t>((value >> 16) & 0xFF),
      static_cast<uint8_t>((value >> 8) & 0xFF),
      static_cast<uint8_t>(value & 0xFF)};
  sendFrame(mode, command, payload, sizeof(payload));
}

void AapEmulator::sendPlaybackResponse(uint8_t mode, uint16_t command) {
  uint8_t payload[1] = {0x00};
  sendFrame(mode, command, payload, sizeof(payload));
}

void AapEmulator::sendModeStatus() {
  uint8_t payload[1] = {currentMode};
  sendFrame(0x00, 0x0004, payload, sizeof(payload));
}

uint8_t AapEmulator::checksum(const uint8_t* data, size_t length) const {
  uint16_t sum = 0;
  for (size_t index = 0; index < length; ++index) {
    sum += data[index];
  }
  return static_cast<uint8_t>(0x100 - (sum & 0xFF));
}
