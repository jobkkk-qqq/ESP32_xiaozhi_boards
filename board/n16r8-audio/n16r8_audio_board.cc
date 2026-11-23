#include <driver/i2c_master.h>
#include <esp_log.h>

#include "boards/common/wifi_board.h"
#include "application.h"
#include "button.h"
#include "codecs/es8311_audio_codec.h"
#include "config.h"

#define TAG "N16R8AudioBoard"

// ESP32-S3-N16R8 + ES8311/NS4150B 音频模块（无屏、无摄像头）
// 放音：I2S(MCLK4/BCLK5/WS7/DOUT6) -> ES8311 DAC -> NS4150B -> 喇叭
// 录音：ES8311 ADC -> DOUT8 -> ESP32 I2S RX
class N16R8AudioBoard : public WifiBoard {
private:
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    Button boot_button_;

    void InitializeI2c() {
        i2c_master_bus_config_t bus_config = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags = {
                .enable_internal_pullup = 1,
            },
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus_));
        ESP_LOGI(TAG, "I2C 已初始化 (SDA=16 SCL=15)");
    }

    void InitializeButtons() {
        // 短按：开始/打断对话；启动阶段短按：进入配网
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
    }

public:
    N16R8AudioBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeI2c();
        InitializeButtons();
    }

    virtual AudioCodec* GetAudioCodec() override {
        static Es8311AudioCodec audio_codec(
            i2c_bus_, I2C_NUM_0,
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS,
            AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN,
            AUDIO_CODEC_PA_PIN, AUDIO_CODEC_ES8311_ADDR);
        // 麦克风增益：30dB 会削波（实测峰值顶到 32760），降到 20dB
        audio_codec.SetInputGain(20.0f);
        return &audio_codec;
    }

    // 无屏、无摄像头：沿用基类返回的 NoDisplay / nullptr
};

DECLARE_BOARD(N16R8AudioBoard);
