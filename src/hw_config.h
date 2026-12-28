#pragma once

#include <Arduino.h>
#include <driver/i2s.h>

// ===================== I2C =====================
static constexpr int PIN_I2C_SDA = 8;
static constexpr int PIN_I2C_SCL = 9;
static constexpr uint32_t I2C_FREQ_HZ = 100000;

// ===================== I2S0 -> PCM1742E =====================
static constexpr int PIN_I2S_MCLK = 14;
static constexpr int PIN_I2S_BCLK = 15;
static constexpr int PIN_I2S_LRCK = 16;
static constexpr int PIN_I2S_DOUT = 17;
static constexpr i2s_port_t I2S_PORT = I2S_NUM_0;
static constexpr uint32_t SAMPLE_RATE = 48000;

// ===================== TDA7419 (REV 7) =====================
static constexpr uint8_t TDA7419_ADDR = 0x44;

// Subaddresses (Table 7)
static constexpr uint8_t REG_MAIN_SEL       = 0x00;
static constexpr uint8_t REG_LOUDNESS       = 0x01;
static constexpr uint8_t REG_SOFT_MUTE_CLK  = 0x02;
static constexpr uint8_t REG_VOLUME         = 0x03;
static constexpr uint8_t REG_TREBLE         = 0x04;
static constexpr uint8_t REG_MIDDLE         = 0x05;
static constexpr uint8_t REG_BASS           = 0x06;
static constexpr uint8_t REG_SECOND_SEL     = 0x07;
static constexpr uint8_t REG_SUB_MID_BASS   = 0x08;
static constexpr uint8_t REG_MIX_EFFECT     = 0x09;
static constexpr uint8_t REG_SPK_LF         = 0x0A;
static constexpr uint8_t REG_SPK_RF         = 0x0B;
static constexpr uint8_t REG_SPK_LR         = 0x0C;
static constexpr uint8_t REG_SPK_RR         = 0x0D;
static constexpr uint8_t REG_MIX_LEVEL      = 0x0E;
static constexpr uint8_t REG_SUB_ATTEN      = 0x0F;

// Main selector codes (Table 8, D2..D0)
static constexpr uint8_t TDA7419_IN_QD    = 0x00;
static constexpr uint8_t TDA7419_IN_SE1   = 0x01;
static constexpr uint8_t TDA7419_IN_SE2   = 0x02;
static constexpr uint8_t TDA7419_IN_SE3   = 0x03;
static constexpr uint8_t TDA7419_IN_QD_SE = 0x04;
static constexpr uint8_t TDA7419_IN_MUTE  = 0x05;

enum class AudioSource : uint8_t {
    STREAM_CD = 0,
    FM_TUNER  = 1,
    AUX       = 2,
    BLUETOOTH = 3
};

struct SourceConfig {
    const char* name;
    uint8_t inSel;
    uint8_t inputGainDb;
    bool autoZeroOff;
};

static constexpr SourceConfig SOURCES[4] = {
    {"CD / STREAM", TDA7419_IN_SE1, 0, false},
    {"FM TUNER",    TDA7419_IN_QD,  0, false},
    {"AUX",         TDA7419_IN_SE2, 0, false},
    {"BLUETOOTH",   TDA7419_IN_SE3, 0, false},
};
