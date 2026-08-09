#pragma once

#include <Arduino.h>

namespace audio_config {
constexpr int kI2sBclkPin = 26;
constexpr int kI2sLrckPin = 25;
constexpr int kI2sDataPin = 22;
constexpr int kI2sMclkPin = 0;
constexpr int kSampleRate = 44100;
constexpr int kBitsPerSample = 16;
constexpr int kChannels = 2;
constexpr int kBufferCount = 8;
constexpr int kBufferSize = 256;
}  // namespace audio_config
