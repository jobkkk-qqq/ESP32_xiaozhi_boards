#ifndef _BOARD_AUDIO_PLAYER_H_
#define _BOARD_AUDIO_PLAYER_H_

#include <string>
#include <atomic>
#include <thread>

class AudioCodec;

// 从 URL 流式拉取 MP3，解码后经板载喇叭（I2S TX -> NS4168）播放。
// 单实例：同一时间只允许一个播放任务，重复 Start 返回 false。
class AudioPlayer {
public:
    AudioPlayer() = default;
    // codec 由调用方传入（板型的 GetAudioCodec() 结果）；url 任意可拉流的 mp3/http 地址
    bool Start(const std::string& url, AudioCodec* codec);
    void Stop();
    friend void PlayTrampoline(void* arg);
    bool IsPlaying() const { return running_.load(); }
    // 阻塞等待流真正打开（HTTP 200 且开始解码）；超时返回 false
    bool WaitStarted(int timeout_ms);

private:
    void PlayerLoop(const std::string& url, AudioCodec* codec);

    std::atomic<bool> running_{false};
    std::atomic<bool> stop_flag_{false};
    // 0=idle 1=connecting 2=stream-open 3=failed
    std::atomic<int> state_{0};
};

#endif // _BOARD_AUDIO_PLAYER_H_
