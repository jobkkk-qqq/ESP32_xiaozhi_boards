#include <esp_log.h>
#include <expected>

#include "boards/common/wifi_board.h"
#include "application.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "led/circular_strip.h"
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

    // 状态灯亮度档（0-255）。「最低」取 8：上游默认 32；低于 5 时 WS2812 低码距下粉色会失真
    static constexpr uint8_t LED_BRIGHT = 8;
    static constexpr uint8_t LED_LOW = 1;
    static constexpr int LED_BLINK_MS = 400;  // 慢闪：400ms 翻转 ≈ 0.8s 一个亮灭周期

    // 自定义状态灯（覆写上游固定映射）：
    //   说话/通知/升级/激活 = 绿慢闪；聆听/录音测试 = 粉慢闪；待机 = 熄灭
    //   配网 = 蓝闪 500ms、启动 = 蓝快闪、连接中 = 蓝常亮（保留上游蓝色语义）
    // 注意：FadeOut 在 CircularStrip 里是 private，待机熄灭用 SetAllColor 黑替代
    class LmdLedStrip : public CircularStrip {
    public:
        using CircularStrip::CircularStrip;
        void OnStateChanged() override {
            auto state = Application::GetInstance().GetDeviceState();
            const StripColor pink = {LED_BRIGHT, uint8_t(LED_BRIGHT * 3 / 10), uint8_t(LED_BRIGHT * 5 / 10)};
            const StripColor blue = {LED_LOW, LED_LOW, LED_BRIGHT};
            switch (state) {
                case kDeviceStateSpeaking:
                case kDeviceStateNotifying:
                case kDeviceStateUpgrading:
                case kDeviceStateActivating:
                    Blink({0, LED_BRIGHT, 0}, LED_BLINK_MS);   // 绿慢闪
                    break;
                case kDeviceStateListening:
                case kDeviceStateAudioTesting:
                    Blink(pink, LED_BLINK_MS);                 // 粉慢闪
                    break;
                case kDeviceStateIdle:
                    SetAllColor({0, 0, 0});                    // 待机熄灭
                    break;
                case kDeviceStateWifiConfiguring:
                    Blink(blue, 500);
                    break;
                case kDeviceStateStarting:
                    Blink(blue, 200);
                    break;
                case kDeviceStateConnecting:
                    SetAllColor(blue);
                    break;
                default:
                    break;
            }
        }
    };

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
        // 板载 WS2812 单颗，GPIO48（部分板是 GPIO38，不亮则换脚重编）
        // 上游固定映射是「说话=绿常亮、聆听=红常亮」，基类默认返回 NoLed（所以原厂彩虹灯从不亮）
        static LmdLedStrip led(BUILTIN_LED_GPIO, 1);
        static bool brightness_set = false;
        if (!brightness_set) {
            led.SetBrightness(LED_BRIGHT, LED_LOW);
            brightness_set = true;
        }
        return &led;
    }
};

DECLARE_BOARD(Lmd2718Ns4168Board);
