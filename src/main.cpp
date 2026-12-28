#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "hw_config.h"

static AudioSource currentSource = AudioSource::STREAM_CD;
static bool testToneEnabled = true;

static void scanI2C() {
    Serial.println("[I2C] Scanning bus...");
    uint8_t found = 0;
    for (uint8_t addr = 1; addr < 127; ++addr) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf("[I2C] Found 0x%02X\n", addr);
            found++;
        }
    }
    if (!found) {
        Serial.println("[I2C] Nothing found (check pullups & shared GND).");
    }
}

static bool tdaWriteReg(uint8_t subaddr, uint8_t value, bool autoZeroRemain = false) {
    uint8_t sub = subaddr & 0x1F;
    if (autoZeroRemain) sub |= (1 << 6);
    Wire.beginTransmission(TDA7419_ADDR);
    Wire.write(sub);
    Wire.write(value);
    const uint8_t err = Wire.endTransmission();
    if (err != 0) {
        Serial.printf("[TDA] err=%u reg=0x%02X val=0x%02X\n", err, subaddr, value);
        return false;
    }
    return true;
}

static uint8_t encodeAttenDb(int8_t db, bool softStepOff = false) {
    if (db > 15) db = 15;
    uint8_t code = 0x10;
    if (db >= 0) {
        code = static_cast<uint8_t>(15 - db);
    } else {
        int steps = -db;
        if (steps > 79) steps = 79;
        code = static_cast<uint8_t>(0x10 + (steps > 63 ? 63 : steps));
    }
    return (softStepOff ? (1 << 7) : 0) | (code & 0x7F);
}

static void tdaSetSoftMute(bool muted) {
    const uint8_t val = (muted ? 0x00 : (1 << 7)) | (1 << 6) | (0x02 << 4) | (0x04 << 1) | 0x01;
    tdaWriteReg(REG_SOFT_MUTE_CLK, val, true);
}

static void tdaSetSubLPF(uint8_t mode) {
    const uint8_t val = (1 << 7) | (1 << 6) | (1 << 5) | (1 << 3) | (mode & 0x03);
    tdaWriteReg(REG_SUB_MID_BASS, val, true);
}

static void applySource(AudioSource src) {
    currentSource = src;
    const SourceConfig& cfg = SOURCES[static_cast<uint8_t>(src)];
    tdaSetSoftMute(true);
    delay(15);
    uint8_t gain = cfg.inputGainDb > 15 ? 15 : cfg.inputGainDb;
    const uint8_t reg0 = (cfg.autoZeroOff ? (1 << 7) : 0) | (gain << 3) | (cfg.inSel & 0x07);
    tdaWriteReg(REG_MAIN_SEL, reg0, false);
    delay(10);
    tdaSetSoftMute(false);
    Serial.printf("[SRC] %s (reg0=0x%02X)\n", cfg.name, reg0);
}

static void initTDA7419() {
    tdaSetSoftMute(true);
    tdaSetSubLPF(1);
    tdaWriteReg(REG_VOLUME, encodeAttenDb(0, false), true);
    tdaWriteReg(REG_SPK_LF, encodeAttenDb(-6, false), true);
    tdaWriteReg(REG_SPK_RF, encodeAttenDb(-6, false), true);
    tdaWriteReg(REG_SPK_LR, encodeAttenDb(-12, false), true);
    tdaWriteReg(REG_SPK_RR, encodeAttenDb(-12, false), true);
    tdaWriteReg(REG_SUB_ATTEN, encodeAttenDb(-6, false), true);
    applySource(currentSource);
}

static void initI2S() {
    i2s_config_t cfg = {};
    cfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = SAMPLE_RATE;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 256;
    cfg.use_apll = true;
    cfg.tx_desc_auto_clear = true;
    if (i2s_driver_install(I2S_PORT, &cfg, 0, nullptr) != ESP_OK) return;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = PIN_I2S_MCLK;
    pins.bck_io_num = PIN_I2S_BCLK;
    pins.ws_io_num = PIN_I2S_LRCK;
    pins.data_out_num = PIN_I2S_DOUT;
    pins.data_in_num = I2S_PIN_NO_CHANGE;
    i2s_set_pin(I2S_PORT, &pins);
    i2s_zero_dma_buffer(I2S_PORT);
}

static void writeTestTone(float freqHz = 1000.0f, float amplitude = 0.12f) {
    static constexpr size_t FRAMES = 256;
    int32_t buf[FRAMES * 2];
    static double phase = 0.0;
    const double step = (2.0 * PI * freqHz) / SAMPLE_RATE;
    for (size_t i = 0; i < FRAMES; ++i) {
        const int32_t s = static_cast<int32_t>(sin(phase) * amplitude * 2147483647.0);
        buf[i * 2] = s;
        buf[i * 2 + 1] = s;
        phase += step;
        if (phase >= 2.0 * PI) phase -= 2.0 * PI;
    }
    size_t written = 0;
    i2s_write(I2S_PORT, buf, sizeof(buf), &written, portMAX_DELAY);
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_FREQ_HZ);
    scanI2C();
    initI2S();
    initTDA7419();
    Serial.println("[CMD] 1=CD/STREAM 2=FM 3=AUX 4=BT t=tone s=scan");
}

void loop() {
    if (Serial.available()) {
        const char c = static_cast<char>(Serial.read());
        if (c == '1') applySource(AudioSource::STREAM_CD);
        else if (c == '2') applySource(AudioSource::FM_TUNER);
        else if (c == '3') applySource(AudioSource::AUX);
        else if (c == '4') applySource(AudioSource::BLUETOOTH);
        else if (c == 't' || c == 'T') testToneEnabled = !testToneEnabled;
        else if (c == 's' || c == 'S') scanI2C();
    }
    if (testToneEnabled && currentSource == AudioSource::STREAM_CD) {
        writeTestTone(1000.0f, 0.12f);
    } else {
        delay(10);
    }
}
