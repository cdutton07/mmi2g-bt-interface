#pragma once

#include <Arduino.h>

namespace hardware_pins {
// I2S pins
constexpr int kI2sBclkPin = 26;
constexpr int kI2sWSPin = 25;
constexpr int kI2sDataPin = 27;

// UART pins
constexpr int kUartTxPin = 17;
constexpr int kUartRxPin = 16;
constexpr int kAccessoryDetectPin = 21;
constexpr int kPowerEnablePin = 18;
constexpr int kStatusLedPin = 2;
}  // namespace hardware_pins
