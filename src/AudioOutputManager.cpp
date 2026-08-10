#include "AudioOutputManager.h"

#include "AudioOutputConfig.h"
#include "HardwarePins.h"

AudioOutputManager* AudioOutputManager::s_instance = nullptr;

AudioOutputManager& AudioOutputManager::instance() {
  if (s_instance == nullptr) {
    s_instance = new AudioOutputManager();
  }
  return *s_instance;
}

void AudioOutputManager::begin() {
  if (initialized) return;

  Serial.println("Initializing audio output path...");

  i2s_config_t i2s_config = {};
  i2s_config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  i2s_config.sample_rate = audio_config::kSampleRate;
  i2s_config.bits_per_sample = (i2s_bits_per_sample_t)audio_config::kBitsPerSample;
  i2s_config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  i2s_config.communication_format = (i2s_comm_format_t)(I2S_COMM_FORMAT_STAND_I2S);
  i2s_config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  i2s_config.dma_buf_count = audio_config::kBufferCount;
  i2s_config.dma_buf_len = audio_config::kBufferSize;
  i2s_config.use_apll = false;
  i2s_config.tx_desc_auto_clear = true;

  if (i2s_driver_install(I2S_NUM_0, &i2s_config, 0, nullptr) != ESP_OK) {
    Serial.println("I2S driver install failed");
    return;
  }

  i2s_pin_config_t pin_config = {};
  pin_config.bck_io_num = hardware_pins::kI2sBclkPin;
  pin_config.ws_io_num = hardware_pins::kI2sWSPin;
  pin_config.data_out_num = hardware_pins::kI2sDataPin;
  pin_config.data_in_num = I2S_PIN_NO_CHANGE; // Data input is not used
  pin_config.mck_io_num = I2S_PIN_NO_CHANGE;  // MCLK is not used

  if (i2s_set_pin(I2S_NUM_0, &pin_config) != ESP_OK) {
    Serial.println("I2S pin setup failed");
    return;
  }

  const i2s_channel_t channel_mode =
      audio_config::kChannels == 1 ? I2S_CHANNEL_MONO : I2S_CHANNEL_STEREO;
  i2s_set_clk(I2S_NUM_0, audio_config::kSampleRate,
              (i2s_bits_per_sample_t)audio_config::kBitsPerSample, channel_mode);
  i2s_zero_dma_buffer(I2S_NUM_0);

  i2sConfigured = true;
  initialized = true;
  Serial.println("I2S audio output ready");
}

void AudioOutputManager::loop() {
  if (!initialized) return;
}

void AudioOutputManager::setMuted(bool isMuted) {
  muted = isMuted;
}

bool AudioOutputManager::writeData(const uint8_t* data, size_t length) {
  if (!initialized || !data || length == 0 || muted) {
    return false;
  }

  size_t written = 0;
  esp_err_t err = i2s_write(I2S_NUM_0, data, length, &written, portMAX_DELAY);
  return err == ESP_OK && written == length;
}

void AudioOutputManager::onStreamData(const uint8_t* data, uint32_t length) {
  instance().writeData(data, length);
}

const char* AudioOutputManager::getStateString() const {
  if (!initialized) return "Uninitialized";
  if (muted) return "Muted";
  return i2sConfigured ? "Ready" : "Idle";
}
