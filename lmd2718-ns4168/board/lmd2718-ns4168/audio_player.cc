#include "audio_player.h"

#include "minimp3.h"
#include <esp_http_client.h>
#include <esp_log.h>
#include <algorithm>
#include <cstring>
#include <thread>
#include <vector>

#include "audio_codec.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char* TAG = "AudioPlayer";

struct PlayArgs {
    AudioPlayer* self;
    std::string url;
    AudioCodec* codec;
};

void PlayTrampoline(void* arg) {
    PlayArgs* a = static_cast<PlayArgs*>(arg);
    a->self->PlayerLoop(a->url, a->codec);
    delete a;
    vTaskDelete(nullptr);
}

bool AudioPlayer::Start(const std::string& url, AudioCodec* codec) {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return false;  // 已有播放任务
    }
    stop_flag_ = false;
    state_ = 1;  // connecting
    PlayArgs* args = new PlayArgs{this, url, codec};
    if (xTaskCreate(PlayTrampoline, "mp3play", 16384, args, 5, nullptr) != pdPASS) {
        delete args;
        running_ = false;
        state_ = 0;
        return false;
    }
    return true;
}

bool AudioPlayer::WaitStarted(int timeout_ms) {
    int waited = 0;
    while (waited < timeout_ms) {
        int s = state_.load();
        if (s == 2) return true;
        if (s == 3) return false;
        vTaskDelay(pdMS_TO_TICKS(100));
        waited += 100;
    }
    return false;  // 超时视为失败
}

void AudioPlayer::Stop() { stop_flag_ = true; }

void AudioPlayer::PlayerLoop(const std::string& url, AudioCodec* codec) {
    ESP_LOGI(TAG, "play_url: %s", url.c_str());
    codec->EnableOutput(true);

    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.timeout_ms = 8000;
    cfg.buffer_size = 4096;
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (client == nullptr) {
        ESP_LOGE(TAG, "http client init failed");
        state_ = 3;
        running_ = false;
        return;
    }
    if (esp_http_client_open(client, -1) != ESP_OK) {
        ESP_LOGE(TAG, "http open failed");
        esp_http_client_cleanup(client);
        state_ = 3;
        running_ = false;
        return;
    }
    esp_http_client_fetch_headers(client);
    int status = esp_http_client_get_status_code(client);
    if (status != 200) {
        ESP_LOGE(TAG, "http status %d, abort", status);
        esp_http_client_close(client);
        esp_http_client_cleanup(client);
        state_ = 3;
        running_ = false;
        return;
    }
    state_ = 2;  // 流已打开，WaitStarted 放行

    mp3dec_t dec;
    mp3dec_init(&dec);
    std::vector<uint8_t> inbuf;
    inbuf.reserve(24 * 1024);
    size_t consumed = 0;
    uint8_t chunk[2048];
    std::vector<int16_t> pcm(MINIMP3_MAX_SAMPLES_PER_FRAME);
    std::vector<int16_t> pend;   // 解码出的 mono 样本（待重采样到 24k）
    size_t pend_used = 0;
    double frac = 0.0;
    std::vector<int16_t> out;    // 24kHz mono，写给喇叭
    out.reserve(1152);
    bool eof = false;

    while (!stop_flag_) {
        // 1) 网络读一段
        if (!eof) {
            int len = esp_http_client_read(client, reinterpret_cast<char*>(chunk), sizeof(chunk));
            if (len > 0) {
                inbuf.insert(inbuf.end(), chunk, chunk + len);
            } else {
                eof = true;
                if (inbuf.empty() && pend_used + 1 >= pend.size()) {
                    break;
                }
            }
        }

        // 2) 缓冲里能解几帧解几帧
        bool starved = false;
        while (!stop_flag_) {
            size_t remain = inbuf.size() - consumed;
            if (remain < 4) {
                starved = true;
                break;
            }
            mp3dec_frame_info_t info;
            int samples = mp3dec_decode_frame(&dec, inbuf.data() + consumed,
                                              (int)remain, pcm.data(), &info);
            if (info.frame_bytes == 0) {
                consumed += 1;  // 帧同步失败，跳字节重找
                continue;
            }
            consumed += info.frame_bytes;
            if (samples <= 0) {
                continue;
            }
            for (int i = 0; i < samples; i++) {
                int32_t acc = 0;
                for (int ch = 0; ch < info.channels; ch++) {
                    acc += pcm[(size_t)i * info.channels + ch];
                }
                pend.push_back((int16_t)(acc / info.channels));
            }
            // 线性重采样到 24kHz
            double step = (double)info.hz / 24000.0;
            for (;;) {
                if (pend_used + 1 >= pend.size()) {
                    starved = true;
                    break;
                }
                double v = pend[pend_used] * (1.0 - frac) + pend[pend_used + 1] * frac;
                out.push_back((int16_t)std::clamp(v, -32768.0, 32767.0));
                frac += step;
                while (frac >= 1.0) {
                    frac -= 1.0;
                    pend_used += 1;
                    if (pend_used + 1 >= pend.size()) {
                        break;
                    }
                }
                if (out.size() >= 1152) {
                    codec->Write(out.data(), (int)out.size());
                    out.clear();
                }
            }
            if (pend_used > 16384) {
                pend.erase(pend.begin(), pend.begin() + (long)pend_used);
                pend_used = 0;
            }
            if (consumed > 8192) {
                inbuf.erase(inbuf.begin(), inbuf.begin() + (long)consumed);
                consumed = 0;
            }
        }

        // 3) 结束条件：网络读完 + 缓冲解完 + 重采样追平
        if (eof && starved && consumed >= inbuf.size() && pend_used + 1 >= pend.size()) {
            break;
        }
    }

    if (!out.empty()) {
        codec->Write(out.data(), (int)out.size());
    }
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    ESP_LOGI(TAG, "playback finished/stopped");
    state_ = 0;
    running_ = false;
    vTaskDelete(nullptr);
}
