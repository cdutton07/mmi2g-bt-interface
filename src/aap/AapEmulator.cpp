#include "AapEmulator.h"

#include <HardwareSerial.h>

#include "../config/HardwarePins.h"

namespace {
constexpr uint8_t kHeader0 = 0xFF;
constexpr uint8_t kHeader1 = 0x55;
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

  while (Serial2.available()) {
    processByte(static_cast<uint8_t>(Serial2.read()));
  }
}

void AapEmulator::processByte(uint8_t byte) {
  if (frameIndex == 0 && byte != kHeader0) {
    return;
  }

  if (frameIndex == 1 && byte != kHeader1) {
    frameIndex = 0;
    return;
  }

  frameBuffer[frameIndex++] = byte;

  if (frameIndex >= 5) {
    processFrame();
    frameIndex = 0;
  }
}

void AapEmulator::processFrame() {
  if (frameBuffer[0] != kHeader0 || frameBuffer[1] != kHeader1) {
    return;
  }

  const uint8_t mode = frameBuffer[2];
  const uint8_t command = frameBuffer[3];
  const uint8_t expectedChecksum = frameBuffer[4];

  if (expectedChecksum != checksum(mode, command)) {
    Serial.println("AAP frame checksum mismatch");
    return;
  }

  if (!handshakeComplete && mode == 0x00) {
    handshakeComplete = true;
    sendAck(mode, command);
  }

  translator.handleCommand(mode, command);

  Serial.print("AAP command received: mode=");
  Serial.print(mode, HEX);
  Serial.print(" command=");
  Serial.println(command, HEX);
}

void AapEmulator::sendAck(uint8_t mode, uint8_t command) {
  uint8_t reply[5] = {0xFF, 0x55, mode, command, checksum(mode, command)};
  Serial2.write(reply, sizeof(reply));
}

uint8_t AapEmulator::checksum(uint8_t mode, uint8_t command) const {
  return static_cast<uint8_t>((mode + command) & 0xFF);
}
