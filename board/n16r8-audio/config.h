#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// 音频采样率：ES8311 单端口全双工要求收发同速率（xiaozhi 内部再重采样到 16k 给识别）
#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// ---- ES8311 控制总线（I2C）----
#define AUDIO_CODEC_I2C_SDA_PIN  GPIO_NUM_16
#define AUDIO_CODEC_I2C_SCL_PIN  GPIO_NUM_15

// ---- I2S 全双工：收发共用一组时钟 ----
#define AUDIO_I2S_GPIO_MCLK  GPIO_NUM_4
#define AUDIO_I2S_GPIO_BCLK  GPIO_NUM_5
#define AUDIO_I2S_GPIO_WS    GPIO_NUM_7
#define AUDIO_I2S_GPIO_DOUT  GPIO_NUM_6   // ESP32 -> 模块（放音）
#define AUDIO_I2S_GPIO_DIN   GPIO_NUM_8   // 模块 -> ESP32（录音，模块 DOUT 脚）

// NS4150B 功放常开，无使能脚
#define AUDIO_CODEC_PA_PIN       GPIO_NUM_NC
#define AUDIO_CODEC_ES8311_ADDR  ES8311_CODEC_DEFAULT_ADDR

// 按键：只有 BOOT 一个（GPIO0）
#define BOOT_BUTTON_GPIO        GPIO_NUM_0
#define VOLUME_UP_BUTTON_GPIO   GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_NC

// 无外设
#define BUILTIN_LED_GPIO        GPIO_NUM_NC

#endif // _BOARD_CONFIG_H_
