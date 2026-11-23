# ESP32-S3-N16R8 + ES8311 跑小智（xiaozhi-esp32 2.6.0）

一块自己搭的无屏、无摄像头语音助手：ESP32-S3-N16R8 开发板 + ES8311 音频模块（带 NS4150B 功放）+ 小喇叭，跑开源项目 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) **2.6.0**，用自建板型 `n16r8-audio`。

本文所有数字、引脚、偏移、哈希都来自实机与构建产物，不是照文档抄的。凡未确认的地方会明说。

## 一、硬件

| 件 | 型号 | 说明 |
|---|---|---|
| 主控 | ESP32-S3-WROOM-1 **N16R8** | 16 MB flash（实测 `spi_flash: detected chip: boya`）+ 8 MB octal PSRAM |
| 音频 | **ES8311** 编解码模块 | 板上带 NS4150B 功放，I2C 控制 + I2S 单端口全双工 |
| 输出 | 小喇叭 | 接模块 SPK± |
| 载板 | 830 面包板 | 杜邦线连接，无 PCB |

**供电注意**：这块开发板丝印着 5V 的那一脚，实测电压只有 **0.09–0.2 V**，是死脚。音频模块的 VCC 只能接 **3V3**。接那个 5V 脚会表现为「上电但模块完全不工作」，很容易误判成模块坏了。

## 二、接线

逐根的完整对照表在 **[docs-wiring-pinout.md](docs-wiring-pinout.md)**（含模块脚名别名、DOUT/DIN 交叉陷阱、通电前自查清单、按现象定位）。下面是汇总，权威依据仍是 `board/n16r8-audio/config.h`。

![面包板实物](images/breadboard-01.jpg)

| ESP32-S3 引脚 | 方向 | 音频模块引脚 | 用途 |
|---|---|---|---|
| GPIO16 | ↔ | SDA | ES8311 控制总线（I2C0） |
| GPIO15 | ↔ | SCL | 同上 |
| GPIO4 | → | MCLK | I2S 主时钟 |
| GPIO5 | → | SCLK / BCLK | I2S 位时钟 |
| GPIO7 | → | LRCK / WS | I2S 帧时钟（左右声道） |
| GPIO6 | → | DIN | **放音**数据：ESP32 → 模块 |
| GPIO8 | ← | DOUT | **录音**数据：模块 → ESP32 |
| 3V3 | → | VCC | 供电（**不要接 5V 脚**） |
| GND | — | GND | 共地 |
| — | — | SPK+ / SPK− | 喇叭（经 NS4150B 输出） |
| — | — | PA / EN | 不接：NS4150B 常开，固件里 `PA_PIN = GPIO_NUM_NC` |

两个容易搞错的地方：

1. **DOUT/DIN 是按各自芯片视角命名的，方向相反**。ESP32 的 `DOUT`（发）接模块的 `DIN`（收）；模块的 `DOUT`（发）接 ESP32 的 `DIN`（收）。照「DIN 接 DIN」连，结果是能唤醒但没声音、或者放音正常但录不到音。
2. **模块丝印字号很小**，跳线交叉时肉眼难以逐根核对。可靠办法不是看照片，是烧一个只做放音的最小固件：能出声就说明 I2S 三根时钟 + 供电 + 功放这条链全通。

### 面包板照片

![面包板实物](images/breadboard-01.jpg)

照片**只作布局参考，不用来确定接线**。面包板上跳线交叉处互相遮挡，靠照片反推「哪根线插哪个脚」必然出错；接线表完全取自固件定义 `config.h`，见 [docs-wiring-pinout.md](docs-wiring-pinout.md)。

## 三、自建板型

官方板型都是「屏 + 麦克风 + 喇叭」的整机。这块是裸板 + 面包板：**没有屏、没有摄像头、只有一个 BOOT 键**。套用官方板型会在启动时去找不存在的 ILI9341 和摄像头，白白占掉 PSRAM 池，甚至初始化失败。

xiaozhi 的基类留了路：`Board::GetDisplay()` 默认返回静态 `NoDisplay` 对象（`main/boards/common/board.cc:49-52`，`NoDisplay` 定义在 `main/display/display.h:134`），`GetCamera()` 返回 `nullptr`。所以自建板型**不重写这两个方法**，就自动是「无屏无摄像头」。

`board/n16r8-audio/` 三个文件：

| 文件 | 内容 |
|---|---|
| `config.h` | 引脚定义、采样率、按键、无外设标记 |
| `config.json` | `{"type": "n16r8-audio", "target": "esp32s3"}` |
| `n16r8_audio_board.cc` | `N16R8AudioBoard : public WifiBoard`，初始化 I2C、ES8311、BOOT 键 |

板型实现的关键点：

- `i2c_new_master_bus()` 建 I2C 总线（SDA16 / SCL15，开内部上拉）；
- `GetAudioCodec()` 构造 `Es8311AudioCodec`，传入一对**相同**的采样率、五个 I2S 引脚、`PA_PIN = NC`；
- **麦克风增益 20 dB**：默认 30 dB 时实测峰值顶到 32760（int16 上限）即削波，识别会变差；
- BOOT 键短按：启动阶段进配网，运行中开/打断对话；
- 文件头部必须 `#include "application.h"`，否则编译报 `'Application' has not been declared`。

还要在工程里注册板型，一处补丁两个 hunk、共 7 行，见 [`board/patches/0001-register-n16r8-audio-board.patch`](../board/patches/0001-register-n16r8-audio-board.patch)：`main/Kconfig.projbuild` 加 `config BOARD_TYPE_N16R8_AUDIO`；`main/CMakeLists.txt` 加 `elseif(CONFIG_BOARD_TYPE_N16R8_AUDIO)` 分支设 `BOARD_DIR "n16r8-audio"`。

字体两行在无屏板型下用不到，但其它分支都设了，保持结构一致、避免空变量引入意外。

## 四、参数总表

### 引脚与总线

| 参数 | 值 |
|---|---|
| I2C 端口 | `I2C_NUM_0`（`i2c_new_master_bus`，内部上拉使能） |
| ES8311 I2C 地址 | `ES8311_CODEC_DEFAULT_ADDR`（0x30） |
| I2S 模式 | 单端口全双工，收发共用 MCLK / BCLK / WS |
| 采样率 | 输入 **24000** / 输出 **24000**（必须相等，见 §六） |
| 麦克风增益 | **20 dB**（`SetInputGain(20.0f)`） |
| PA 使能 | `GPIO_NUM_NC`（NS4150B 常开） |
| 按键 | BOOT = GPIO0，无音量键 |
| 指示灯 | 无（`BUILTIN_LED_GPIO = GPIO_NUM_NC`） |

### 编译与烧录

| 参数 | 值 |
|---|---|
| target | `esp32s3` |
| flash 模式 | `dio` |
| flash 频率 | `80m` |
| flash 容量 | `16MB` |
| 串口波特率 | `460800` |
| 复位方式 | 烧完**手按 RST**（RTS 自动复位在这块板上无效） |

### 分区表（解析自 `firmware/partition-table.bin`）

| 名称 | 类型 / 子类型 | 偏移 | 大小 |
|---|---|---|---|
| `nvs` | data / nvs | `0x9000` | 16 KB |
| `otadata` | data / otadata | `0xd000` | 8 KB |
| `phy_init` | data / phy | `0xf000` | 4 KB |
| `ota_0` | app / ota_0 | `0x20000` | 4032 KB |
| `ota_1` | app / ota_1 | `0x410000` | 4032 KB |
| `assets` | data / spiffs | `0x800000` | 8192 KB |

固件 2,098,080 B 约占 ota_0 的一半；assets 镜像 395,910 B 远小于 8192 KB 的 assets 分区，还有余量。

### 版本

| 项 | 值 |
|---|---|
| xiaozhi-esp32 | 2.6.0，commit `4de00ae`（2026-11-14） |
| ESP-IDF | v6.1 |
| 板型 | `n16r8-audio`（自建） |

## 五、编译

在 x86_64 编译机上做（8 核 14 GB）。RK3399 那台 6 核 3.8 GB 编译这套会吃满内存被 OOM 杀掉——实测本地首编在拉取 74 个组件阶段被 kill。

```bash
. /root/esp/esp-idf/export.sh          # ESP-IDF v6.1
cd /root/esp/xiaozhi-esp32
cp sdkconfig.board sdkconfig           # 板型配置，必须在 set-target 之前
idf.py set-target esp32s3
idf.py build
```

`sdkconfig.board` 要在 `set-target` **之前**应用，否则 `sdkconfig` 会被重新生成、板型选择丢失。

首次 `set-target` 需要拉取约 74 个组件，需要网络。

## 六、三个必须动对的开关

这三项错任何一项，现象都是「能开机但唤醒不了」，日志里不会直接告诉你少了哪个开关。

| 配置 | 必须值 | 为什么 |
|---|---|---|
| `CONFIG_FLASH_DEFAULT_ASSETS` | `y`（`CONFIG_FLASH_NONE_ASSETS` 必须 not set） | 唤醒模型 `srmodels.bin` 打包在 assets 分区，关掉 assets 等于把模型删了 |
| `CONFIG_WAKE_WORD_DISABLED` | **not set** | 默认是 `y`，等于全局禁用唤醒词 |
| `CONFIG_USE_AFE_WAKE_WORD` + `CONFIG_SR_WN_WN9S_NIHAOXIAOZHI` | 均为 `y` | 用 AFE WakeNet 引擎，模型选中文「你好小智」 |

另一条硬约束是采样率：`Es8311AudioCodec` 构造函数里有 `assert(input_sample_rate_ == output_sample_rate_)`——ES8311 单端口全双工，收发必须同速率。实测可行取值 **24000 / 24000**（工程里几个 ES8311 板型都是这个值），xiaozhi 内部再重采样到 16 kHz 送识别。写成 16000/24000 会在启动瞬间断言失败、无限重启。

完整配置见 [`board/sdkconfig.board`](../board/sdkconfig.board)。

## 七、烧录

| 偏移 | 文件 | 大小 |
|---|---|---|
| `0x0` | `bootloader.bin` | 15,536 B |
| `0x8000` | `partition-table.bin` | 3,072 B |
| `0xd000` | `ota_data_initial.bin` | 8,192 B |
| `0x20000` | `xiaozhi.bin` | 2,098,080 B |
| `0x800000` | `generated_assets.bin` | 395,910 B |

```bash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 erase-flash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin \
  0x20000 xiaozhi.bin 0x800000 generated_assets.bin
```

**`generated_assets.bin` 不能漏**。唤醒模型在里面，只烧 `xiaozhi.bin` 的结果是固件能跑、`detector: none`、怎么喊都没反应。

**不要跳过 `erase-flash`**。从别的固件切过来时 otadata 里的残留会导致启动异常。

### 语音提示音不用单独烧

「开机问候」「正在配网」「激活码是……」这些提示音**不是独立文件**，已经编译进 `xiaozhi.bin`：构建时 `scripts/gen_lang.py` 把 `main/assets/locales/zh-CN/*.ogg` 生成成 `lang_config.h` 里的 `asm("_binary_0_ogg_start")` 符号，CMake 用 `EMBED_FILES` 塞进应用镜像。

实测：`xiaozhi.bin` 里 `OggS` 魔数出现 **86 次**，`generated_assets.bin` 里 **0 次**。assets 分区只装字体、`index.json`、`srmodels.bin`。

提示音源文件（16 个中文 + 5 个通用音效）在 [`assets/`](../assets/)，只为让这套固件的构成可查、可重建。

## 八、验证

启动日志里这几行同时出现，才算真正通了：

```
esp_psram: Adding pool of 8192K
spi_flash: detected chip: boya                 ← 16MB
MODEL_LOADER: Successfully load srmodels       ← 唤醒模型加载成功
AFE_CONFIG: Set WakeNet Model: wn9s_nihaoxiaozhi
AFE Pipeline: [input] -> |VAD(WebRTC)| -> |WakeNet(wn9s_nihaoxiaozhi,)| -> [output]
AfeAudioEngine: Initialized FD AFE, detector: WakeNet, feed: 512
Startup wake word hint: Say "你好小智" to wake me.
```

功能层面验证过两件事：喊「你好小智」能唤醒并进入对话；拍手也能触发（VAD 路径）。声音输出端到端通过：I2S → ES8311 DAC → NS4150B → 喇叭。

## 九、问题清单（12 条）

### 接线与供电

| # | 现象 | 根因 | 修法 |
|---|---|---|---|
| 1 | 模块完全不工作，主控正常 | 丝印 5V 脚实测只有 0.09–0.2 V，是死脚 | VCC 改接 3V3 |
| 2 | 能唤醒但没声音／放音正常但录不到音 | DOUT/DIN 按「同名相连」，方向反了 | ESP32 DOUT(6)→模块 DIN；模块 DOUT→ESP32 DIN(8) |
| 3 | 串口频繁 0 字节，抓不到日志 | 当日 dmesg 记录 5 次 USB disconnect，判为线材/接口问题（未换线复测，属推定） | 换线换口；先用 `esptool flash-id` 确认链路稳定 |

### 编译期

| # | 现象 | 根因 | 修法 |
|---|---|---|---|
| 4 | 本地编译在拉取组件阶段被 kill | RK3399 3.8 GB 内存不够（74 个组件） | 迁到 x86_64 8 核 14 GB 编译机 |
| 5 | `error: 'Application' has not been declared` | 板型 `.cc` 漏 `#include "application.h"` | 补 include |
| 6 | 启动瞬间断言失败、无限 `RTC_SW_CPU_RST` 重启 | `assert(input_sample_rate_ == output_sample_rate_)`，配成 16000/24000 | 24000/24000 |

### 运行时

| # | 现象 | 根因 | 修法 |
|---|---|---|---|
| 7 | 能开机，但 `detector: none`，喊不动 | `FLASH_NONE_ASSETS` 把 `srmodels.bin` 所在分区关了 | `CONFIG_FLASH_DEFAULT_ASSETS=y` |
| 8 | 改了 assets 仍唤不醒 | `CONFIG_WAKE_WORD_DISABLED` 默认 `y` | 取消该开关 + 开 `USE_AFE_WAKE_WORD` |
| 9 | 识别率差，波形顶满 | 麦克风增益 30 dB 削波（峰值 32760） | `SetInputGain(20.0f)` |
| 10 | 录音自检日志刷屏「读取失败 ret=0」 | `esp_codec_dev_read()` 成功返回 `ESP_CODEC_DEV_OK`（=0），代码写成 `if (got <= 0)` 把成功当失败 | `if (got != ESP_CODEC_DEV_OK)` |

### 烧录与串口

| # | 现象 | 根因 | 修法 |
|---|---|---|---|
| 11 | 烧完读不到任何串口输出 | 上电进下载模式：`boot:0x3 (DOWNLOAD(USB/UART0))` + `waiting for download`，GPIO0 被拉低（BOOT 键被压／杜邦线搭到 GPIO0） | 处理后正常标识变 `boot:0xb (SPI_FAST_FLASH_BOOT)` |
| 12 | 烧完不启动，`Hard resetting via RTS pin` 无效 | 这块板的 RTS 自动复位拉不起应用 | 手按 RST |

### 两条方法论

**其一：该读源码的读源码。** 上面 12 条里有 4 条（#6 采样率断言、#7 assets、#8 唤醒开关、PA 引脚）本该在编译之前确认，而不是等失败再回头查。工程里已有几个 ES8311 板型，照着它们的采样率写就不会走那段弯路。

**其二：分层排除，别猜。** #11 和 #12 都表现为「串口没输出」，但一个是 GPIO0 电平问题、一个是复位时序问题。区分办法是用一个已知能出声的最小固件做对照：同一块板、同一根线，换固件也一样没输出，就说明问题在板子或烧录流程，不在固件本身。

## 十、文件清单

```
board/n16r8-audio/config.h              引脚与采样率定义
board/n16r8-audio/config.json           板型元数据
board/n16r8-audio/n16r8_audio_board.cc  板型实现
board/sdkconfig.board                   板型编译配置
board/patches/0001-register-n16r8-audio-board.patch   注册板型的 7 行补丁
firmware/xiaozhi.bin                    应用固件（提示音已嵌入）
firmware/generated_assets.bin           assets 分区镜像（字体 + index.json + srmodels.bin）
firmware/bootloader.bin                 二级引导
firmware/partition-table.bin            分区表
firmware/ota_data_initial.bin           OTA 数据初始值
firmware/flash_args                     烧录偏移清单
firmware/VERIFY.md                      与编译机原件的 sha256 比对记录
assets/locales-zh-CN/                   中文提示音 16 个（编译时嵌入 xiaozhi.bin）
assets/common/                          通用音效 5 个（含「叮咚」类提示音）
images/                                 面包板照片
```
