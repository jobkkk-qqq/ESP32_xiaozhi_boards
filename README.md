# ESP32-S3 + ES8311 跑小智（xiaozhi-esp32 2.6.0）

一块自己搭的**无屏、无摄像头**语音助手：ESP32-S3-WROOM-1 N16R8 + ES8311 音频模块（带 NS4150B 功放）+ 小喇叭，面包板杜邦线连接，跑开源项目 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 2.6.0，用自建板型 `n16r8-audio`。

这个仓库放的是**实测能唤醒、能对话的那一版**完整材料：固件产物、板型源码、注册补丁、提示音源文件，以及接线与调试记录。

> 文中所有引脚、偏移、大小、哈希都来自实机与构建产物。未确认的地方会明说。

## 硬件

| 件 | 型号 |
|---|---|
| 主控 | ESP32-S3-WROOM-1 **N16R8**（16 MB flash + 8 MB octal PSRAM） |
| 音频 | **ES8311** 编解码模块，板载 NS4150B 功放 |
| 输出 | 小喇叭（接模块 SPK±） |
| 载板 | 830 面包板 |

**供电坑**：开发板上丝印 5V 的那一脚实测只有 **0.09–0.2 V**，是死脚。模块 VCC 必须接 **3V3**。接错会表现为「上电但模块完全不工作」，很容易误判成模块坏。

![面包板实物](images/breadboard-01.jpg)

> 面包板实拍（830 孔板，红色 ESP32-S3 开发板 + 中间 ES8311 音频模块 + 左上角喇叭）。**照片只作布局参考，不作为接线依据**——逐根接线表由固件定义给出，见 [docs-wiring-pinout.md](docs-wiring-pinout.md)。

## 接线

逐根对照见 **[docs-wiring-pinout.md](docs-wiring-pinout.md)**（9 根连线、模块脚名别名、通电前自查、按现象定位）。下面是速查：

| 信号 | config.h 定义 | GPIO | 模块脚 |
|---|---|---|---|
| SDA | `AUDIO_CODEC_I2C_SDA_PIN` | GPIO16 | SDA |
| SCL | `AUDIO_CODEC_I2C_SCL_PIN` | GPIO15 | SCL |
| MCLK | `AUDIO_I2S_GPIO_MCLK` | GPIO4 | MCLK |
| BCLK | `AUDIO_I2S_GPIO_BCLK` | GPIO5 | SCLK/BCLK |
| WS | `AUDIO_I2S_GPIO_WS` | GPIO7 | LRCK/WS |
| DOUT | `AUDIO_I2S_GPIO_DOUT` | GPIO6 | DIN |
| DIN | `AUDIO_I2S_GPIO_DIN` | GPIO8 | DOUT |
| 3V3 | —（电源） | 3V3 | VCC |
| GND | —（地） | GND | GND |

**DOUT/DIN 方向陷阱**：两者按各自芯片视角命名，方向相反。ESP32 的 DOUT 接模块的 DIN，模块的 DOUT 接 ESP32 的 DIN。照「DIN 接 DIN」连，结果是能唤醒但没声音。

## 直接烧录

`firmware/` 里的五个文件覆盖全部内容（提示音已编进 `xiaozhi.bin`，唤醒模型在 `generated_assets.bin`）：

```bash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 erase-flash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin \
  0x20000 xiaozhi.bin 0x800000 generated_assets.bin
```

烧完**手按 RST**（这块板的 RTS 自动复位拉不起应用）。

启动日志出现下面几行才算通：

```
MODEL_LOADER: Successfully load srmodels
AFE_CONFIG: Set WakeNet Model: wn9s_nihaoxiaozhi
AfeAudioEngine: Initialized FD AFE, detector: WakeNet, feed: 512
Startup wake word hint: Say "你好小智" to wake me.
```

## 从源码构建

```bash
git clone https://github.com/78/xiaozhi-esp32 && cd xiaozhi-esp32
git checkout 4de00ae                                  # 基线：2.6.0
git apply /path/to/board/patches/0001-register-n16r8-audio-board.patch
cp -r /path/to/board/n16r8-audio main/boards/
cp /path/to/board/sdkconfig.board .
cp sdkconfig.board sdkconfig                          # 必须在 set-target 之前
idf.py set-target esp32s3 && idf.py build
```

编译需要 ESP-IDF v6.1 和足够的 RAM——6 核 3.8 GB 的 ARM 小机器会在拉取 74 个组件阶段被 OOM 杀掉，实测在 x86_64（8 核 14 GB）上可编。

## 目录

| 路径 | 内容 |
|---|---|
| [`docs-wiring-pinout.md`](docs-wiring-pinout.md) | **接线对照表**：逐根 9 条连线、DOUT/DIN 交叉陷阱、模块脚名别名、自查清单 |
| [`docs-xiaozhi-es8311-build.md`](docs-xiaozhi-es8311-build.md) | **主文档**：硬件、接线、板型原理、参数总表、分区表、编译烧录、12 个坑 |
| `firmware/` | 五个烧录产物 + `flash_args` + `README.md`（含 sha256）+ `VERIFY.md`（与编译机原件比对） |
| `board/n16r8-audio/` | 板型三件套：`config.h`、`config.json`、`n16r8_audio_board.cc` |
| `board/sdkconfig.board` | 板型编译配置 |
| `board/patches/` | 注册板型的 7 行补丁（已验证可干净应用到基线 `4de00ae`，结果与编译机工作区 sha256 一致） |
| `assets/` | 提示音源文件 21 个（16 中文 + 5 通用音效），编译时由 `EMBED_FILES` 嵌入 `xiaozhi.bin` |
| `images/` | 面包板实拍照片 |

## 三个必动开关

| 配置 | 值 | 漏了会怎样 |
|---|---|---|
| `CONFIG_FLASH_DEFAULT_ASSETS` | `y` | 唤醒模型 `srmodels.bin` 在 assets 分区，关掉就 `detector: none` |
| `CONFIG_WAKE_WORD_DISABLED` | **not set** | 默认是 `y`，等于全局禁用唤醒词 |
| `CONFIG_USE_AFE_WAKE_WORD` + `CONFIG_SR_WN_WN9S_NIHAOXIAOZHI` | `y` | 唤醒引擎不启动 |

另外 ES8311 单端口全双工要求 `input_sample_rate == output_sample_rate`（构造函数里有断言），实测取 **24000 / 24000**；写成 16000/24000 会启动即崩溃、无限重启。

## 许可与来源

- xiaozhi-esp32 本体为上游项目所有（MIT），本仓库只提供自建板型与构建配置；
- `assets/` 下的提示音取自上游 `main/assets/locales/zh-CN/` 与 `main/assets/common/`，同样遵循上游许可；
- `firmware/` 中的二进制由上述源码 + 本仓库补丁与配置编译而成，可用 `firmware/VERIFY.md` 里的命令自行校对。
