# ESP32-S3 跑小智（xiaozhi-esp32 2.6.0）：两块自建板型

同一个 ESP32-S3-WROOM-1 **N16R8** 主控，两代自建音频方案，跑开源项目 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 2.6.0。**两代方案各占一个顶级目录**，互不依赖，可单独取用：

| 目录 | 板型名 | 音频硬件 | 状态 |
|---|---|---|---|
| [`es8311/`](es8311/) | `n16r8-audio` | ES8311 编解码模块（板载 NS4150B 功放） | 实测可用（2026-11-22） |
| [`lmd2718-ns4168/`](lmd2718-ns4168/) | `lmd2718-ns4168` | LMD2718 PDM 麦 + NS4168 功放（淘宝「小智DIY」双芯片模块） | **端到端验收通过（2026-11-28）** |

仓库放的是**实测能唤醒、能对话的那一版**完整材料：固件产物、板型源码、注册补丁、提示音源文件，以及接线与调试记录。

> 文中所有引脚、偏移、大小、哈希都来自实机与构建产物。未确认的地方会明说。

## 两代实拍

| 一代 · ES8311 面包板（`n16r8-audio`） | 二代 · LMD2718+NS4168 成品装盒（`lmd2718-ns4168`） |
|---|---|
| ![一代面包板实拍](es8311/images/breadboard-01.jpg) | ![二代成品装盒实拍](lmd2718-ns4168/images/enclosure-01.jpg) |
| 830 孔面包板 + 杜邦线：红色 ESP32-S3 开发板，中间 ES8311 音频模块（板载 NS4150B 功放），左上角小喇叭。**照片只作布局参考，接线以 [docs-wiring-pinout.md](es8311/docs-wiring-pinout.md) 为准** | 透明外壳成品：ESP32-S3 主板 + 顶部音频模块（LMD2718 PDM 麦 + NS4168 功放，三根信号线）+ 圆形金属网罩小喇叭，USB 供电。**照片只作成品参考，接线以 [docs-lmd2718-ns4168-audio.md](lmd2718-ns4168/docs-lmd2718-ns4168-audio.md) 为准** |

## 最新成果：LMD2718+NS4168（2026-11-28）

### 这套做成了什么

- **驱动**：`NoAudioCodecSimplexPdm`——麦走 I2S0 PDM RX（CLK=GPIO4 / DATA=GPIO5），放音走 I2S1 标准 TX（SDA=6 / BCLK=7 / LRCLK=15），输入 16k / 输出 24k。PDM 麦与 I2S 麦驱动不通用，这是与一代方案的本质区别。
- **接线只有 7 根**：逐根对照见 [lmd2718-ns4168/docs-lmd2718-ns4168-audio.md](lmd2718-ns4168/docs-lmd2718-ns4168-audio.md)。电源脚（丝印 VCC）按官方 wiki 接 **3V3**；卖家页「建议 5V 功率更大」依赖板载 LDO 之说，未实测，未采纳。
- **自定义状态灯**：`CircularStrip` 子类覆写 `OnStateChanged`——说话=绿慢闪、聆听=粉慢闪、待机=熄灭、配网=蓝闪；亮度 8/255。这块板的三颗 LED（电源/数据/RGB）实测出厂脱节、全程不亮（55 秒 USB 大流量判别法），灯不亮不影响功能，换板即亮。
- **验收路径**：烧录（双侧 sha256 比对）→ 配网（softAP → `192.168.4.1`）→ 唤醒「你好小智」→ 云端对话 → 放歌，全部通过。绑定过的芯片重连后服务器按 MAC 自动认回，无需再输验证码。

### 官方功率数字（datasheet 级）

| 件 | 关键数字 |
|---|---|
| ESP32-S3-WROOM-1 | Wi-Fi TX 峰值 **355 mA**（802.11b，100% 占空比）；RX 95–97 mA；modem-sleep@240MHz 33–48 mA；轻睡 240 µA、深睡 7 µA |
| NS4168 | 输出 **2.5W**（5V/4Ω，THD 10%；3V3 供电按电压平方折算 ≈1.1W 上限）；静态 13 mA；效率 80%。官方封顶 2.5W，卖家「5W」是虚标 |
| LMD2718 | 1.62–3.6 V，约 750 µA |

整机（3V3 配置）：待机听唤醒约 0.17–0.21 W；放歌/对话峰值 5V USB 侧约 0.4–0.8 A。USB 2.0 口 500 mA 预算、两级无源 hub 都会紧，**长期供电别走无源 hub**。

## 目录结构

```
es8311/                          一代（I2S 编解码方案）
├── docs-xiaozhi-es8311-build.md    主文档：硬件/接线/板型原理/分区表/编译烧录/12 个坑
├── docs-wiring-pinout.md           接线对照表：9 条连线、DOUT/DIN 交叉陷阱、自查清单
├── firmware/                       五件套 + flash_args + README + VERIFY（sha256）
├── board/                          n16r8-audio 三件套 + sdkconfig.board + patches/0001
├── assets/                         提示音源文件 21 个（EMBED_FILES 嵌入 xiaozhi.bin）
└── images/                         面包板实拍

lmd2718-ns4168/                  二代（PDM 麦 + I2S 功放方案）
├── docs-lmd2718-ns4168-audio.md    主文档：模块解剖/7 根接线/电源 3V3/按现象定位
├── firmware/                       五件套 + README（烧录与重配网）+ VERIFY（sha256 全表）
├── board/                          板型四件套（.cc 含自定义状态灯子类）+ patches/0002
├── assets/lmd2718-ns4168-wiring.html   接线图（浏览器打开，连线方向 + 陷阱标注）
└── images/                         成品装盒实拍
```

## 通用必动开关（两代方案都要）

| 配置 | 值 | 漏了会怎样 |
|---|---|---|
| `CONFIG_FLASH_DEFAULT_ASSETS` | `y` | 唤醒模型 `srmodels.bin` 在 assets 分区，关掉就 `detector: none` |
| `CONFIG_WAKE_WORD_DISABLED` | **not set** | 默认是 `y`，等于全局禁用唤醒词 |
| `CONFIG_USE_AFE_WAKE_WORD` + `CONFIG_SR_WN_WN9S_NIHAOXIAOZHI` | `y` | 唤醒引擎不启动 |

一代（ES8311）另有一个独有坑：单端口全双工要求 `input_sample_rate == output_sample_rate`（构造函数断言），实测取 **24000/24000**；写成 16000/24000 会启动即崩溃、无限重启。详见 [`es8311/docs-xiaozhi-es8311-build.md`](es8311/docs-xiaozhi-es8311-build.md)。

## 许可与来源

- xiaozhi-esp32 本体为上游项目所有（MIT），本仓库只提供自建板型与构建配置；
- `es8311/assets/` 下的提示音取自上游 `main/assets/locales/zh-CN/` 与 `main/assets/common/`，同样遵循上游许可；
- 两个 `firmware/` 目录里的二进制由上述源码 + 各自补丁与配置编译而成，可用各自 `VERIFY.md` 里的命令自行校对。
