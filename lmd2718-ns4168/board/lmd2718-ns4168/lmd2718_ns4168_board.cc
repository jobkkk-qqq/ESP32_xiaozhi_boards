#include <esp_log.h>
#include <expected>

#include "boards/common/wifi_board.h"
#include "application.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "led/single_led.h"
#include "mcp_server.h"
#include "audio_player.h"
#include "config.h"

#define TAG "Lmd2718Ns4168Board"

// ESP32-S3-N16R8 + LMD2718/NS4168 音频模块（无屏、无摄像头）
// 放音：I2S1 TX (BCLK7/LRCK15/DOUT6) -> NS4168 -> 1.25mm 喇叭座
// 录音：LMD2718 PDM -> CLK4/DATA5 -> ESP32-S3 I2S0 PDM RX
// 供电：模块电源脚（丝印 VCC，接口表写 5V）建议接开发板 5V，板载 3.3V 稳压芯片给麦克风供电
class Lmd2718Ns4168Board : public WifiBoard {
private:
    Button boot_button_;
    AudioPlayer player_;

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

    void InitializeTools() {
        // 设备端 MCP 工具：云端 LLM 可直接指挥喇叭播放任意 URL 音频
        McpServer::GetInstance().AddTool(
            "self.player.play_url",
            "Play an MP3 audio file from a URL on this speaker. "
            "Music downloaded by the Hermes server is served on the LAN at "
            "http://192.168.1.111:8899/ — build full URLs like "
            "http://192.168.1.111:8899/<ascii-filename>.mp3 (ASCII filenames only). "
            "The tool returns success only after the stream is confirmed open.",
            PropertyList({Property("url", kPropertyTypeString)}),
            [this](const PropertyList& properties) -> ToolResult {
                auto url = properties["url"].value<std::string>();
                ESP_LOGI(TAG, "play_url tool: %s", url.c_str());
                if (!player_.Start(url, GetAudioCodec())) {
                    return std::unexpected("A playback is already running. Say stop first.");
                }
                if (!player_.WaitStarted(6000)) {
                    return std::unexpected(
                        "Playback failed: could not fetch audio from that URL. "
                        "For Hermes-downloaded songs use http://192.168.1.111:8899/<filename>.mp3");
                }
                return true;
            });
        McpServer::GetInstance().AddTool(
            "self.player.stop",
            "Stop the current audio playback.",
            PropertyList(),
            [this](const PropertyList&) -> ToolResult {
                player_.Stop();
                return true;
            });
    }

public:
    Lmd2718Ns4168Board() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeButtons();
        InitializeTools();
    }

    virtual AudioCodec* GetAudioCodec() override {
        // NoAudioCodecSimplexPdm：喇叭标准 I2S TX(I2S1) + 麦克风 PDM RX(I2S0)
        // v2.6.0 原生类，SOC_I2S_SUPPORTS_PDM_RX 在 ESP32-S3 上可用
        static NoAudioCodecSimplexPdm audio_codec(
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_PDM_MIC_GPIO_CLK, AUDIO_PDM_MIC_GPIO_DATA);
        return &audio_codec;
    }

    // 无屏、无摄像头：沿用基类返回的 NoDisplay / nullptr

    virtual Led* GetLed() override {
        // 板载 WS2812 彩虹灯，小智 S3 开发板标准接法在 GPIO48
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }
};

DECLARE_BOARD(Lmd2718Ns4168Board);
