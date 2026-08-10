#pragma once

#include <Arduino.h>

namespace audio_config {
constexpr int kSampleRate = 44100;
constexpr int kBitsPerSample = 16;
constexpr int kChannels = 2;
constexpr int kBufferCount = 8;
constexpr int kBufferSize = 256;
}  // namespace audio_config
