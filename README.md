# ESP32-S3 跑小智（xiaozhi-esp32 2.6.0）：两块自建板型

同一个 ESP32-S3-WROOM-1 **N16R8** 主控，两代自建音频方案，跑开源项目 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 2.6.0：

| 方案 | 板型名 | 音频硬件 | 状态 |
|---|---|---|---|
| 一代：I2S 编解码 | `n16r8-audio` | ES8311 模块（板载 NS4150B 功放） | 实测可用（2026-11-22） |
| 二代：PDM 麦 + I2S 功放 | `lmd2718-ns4168` | LMD2718 PDM 麦 + NS4168 功放（淘宝「小智DIY」双芯片模块） | **端到端验收通过（2026-11-28）** |

这个仓库放的是**实测能唤醒、能对话的那一版**完整材料：固件产物、板型源码、注册补丁、提示音源文件，以及接线与调试记录。

> 文中所有引脚、偏移、大小、哈希都来自实机与构建产物。未确认的地方会明说。

## 最新成果：LMD2718+NS4168（2026-11-28）

![成品装盒实拍](images/enclosure-01.jpg)

> 成品装盒实拍：透明盒内 ESP32-S3 主板 + 顶部音频模块（LMD2718+NS4168，三根信号线）+ 圆形金属网罩小喇叭，USB 供电。**照片只作成品参考，不作为接线依据**——接线以固件定义为准，见 [docs-lmd2718-ns4168-audio.md](docs-lmd2718-ns4168-audio.md)。

### 这套做成了什么

- **驱动**：`NoAudioCodecSimplexPdm`——麦走 I2S0 PDM RX（CLK=GPIO4 / DATA=GPIO5），放音走 I2S1 标准 TX（SDA=6 / BCLK=7 / LRCLK=15），输入 16k / 输出 24k。PDM 麦与 I2S 麦驱动不通用，这是与一代方案的本质区别。
- **接线只有 7 根**：逐根对照见 [docs-lmd2718-ns4168-audio.md](docs-lmd2718-ns4168-audio.md)。电源脚（丝印 VCC）按官方 wiki 接 **3V3**；卖家页「建议 5V 功率更大」依赖板载 LDO 之说，未实测，未采纳。
- **自定义状态灯**：`CircularStrip` 子类覆写 `OnStateChanged`——说话=绿慢闪、聆听=粉慢闪、待机=熄灭、配网=蓝闪；亮度 8/255。这块板的三颗 LED（电源/数据/RGB）实测出厂脱节、全程不亮（55 秒 USB 大流量判别法），灯不亮不影响功能，换板即亮。
- **验收路径**：烧录（双侧 sha256 比对）→ 配网（softAP → `192.168.4.1`）→ 唤醒「你好小智」→ 云端对话 → 放歌，全部通过。绑定过的芯片重连后服务器按 MAC 自动认回，无需再输验证码。

### 官方功率数字（datasheet 级）

| 件 | 关键数字 |
|---|---|
| ESP32-S3-WROOM-1 | Wi-Fi TX 峰值 **355 mA**（802.11b，100% 占空比）；RX 95–97 mA；modem-sleep@240MHz 33–48 mA；轻睡 240 µA、深睡 7 µA |
| NS4168 | 输出 **2.5W**（5V/4Ω，THD 10%；3V3 供电按电压平方折算 ≈1.1W 上限）；静态 13 mA；效率 80%。官方封顶 2.5W，卖家「5W」是虚标 |
| LMD2718 | 1.62–3.6 V，约 750 µA |

整机（3V3 配置）：待机听唤醒约 0.17–0.21 W；放歌/对话峰值 5V USB 侧约 0.4–0.8 A。USB 2.0 口 500 mA 预算、两级无源 hub 都会紧，**长期供电别走无源 hub**。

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
| [`docs-wiring-pinout.md`](docs-wiring-pinout.md) | **一代接线对照表**：逐根 9 条连线、DOUT/DIN 交叉陷阱、模块脚名别名、自查清单 |
| [`docs-xiaozhi-es8311-build.md`](docs-xiaozhi-es8311-build.md) | **一代主文档**：硬件、接线、板型原理、参数总表、分区表、编译烧录、12 个坑 |
| [`docs-lmd2718-ns4168-audio.md`](docs-lmd2718-ns4168-audio.md) | **二代主文档**：模块里是什么、7 根接线、电源 3V3、GPIO 冲突表、按现象定位 |
| [`firmware/`](firmware/README.md) | 一代（ES8311）五个烧录产物 + `flash_args` + `README.md` + `VERIFY.md` |
| [`firmware/lmd2718-ns4168/`](firmware/lmd2718-ns4168/README.md) | 二代固件五件套 + README（烧录命令与重配网说明）+ `VERIFY.md`（sha256 全表） |
| `board/n16r8-audio/` | 一代板型三件套：`config.h`、`config.json`、`n16r8_audio_board.cc` |
| `board/lmd2718-ns4168/` | 二代板型三件套（`.cc` 内含自定义状态灯子类） |
| `board/sdkconfig.board` | 一代板型编译配置 |
| `board/patches/` | 两个板型的注册补丁（0001 → n16r8-audio，0002 → lmd2718-ns4168） |
| [`assets/lmd2718-ns4168-wiring.html`](assets/lmd2718-ns4168-wiring.html) | 二代接线图（浏览器打开，连线方向 + 陷阱标注） |
| `assets/` | 提示音源文件 21 个（16 中文 + 5 通用音效），编译时由 `EMBED_FILES` 嵌入 `xiaozhi.bin` |
| `images/` | 面包板实拍（一代）+ 成品装盒实拍（二代，`enclosure-01.jpg`） |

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
