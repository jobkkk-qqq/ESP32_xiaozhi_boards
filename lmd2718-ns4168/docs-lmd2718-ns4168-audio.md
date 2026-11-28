# LMD2718+NS4168 音频模块 × ESP32-S3（接线 + 固件）

![成品装盒实拍](images/enclosure-01.jpg)

> 成品实拍：透明盒内 ESP32-S3 主板 + 顶部音频模块（LMD2718 PDM 麦 + NS4168 功放，三根信号线接主板）+ 圆形金属网罩小喇叭，USB 供电。**照片只作成品参考，不作为接线依据**。

**接线表的唯一来源是配对固件的引脚定义**——本模块的官方配对固件是 Media Saber（小智生态衍生），引脚以它的官方接线文档为准（wiki.msaber.fun/client/esp32/wiring）。实物丝印、卖家图、拍脑袋，一律不作接线依据。

- 电路图（连线方向 + 陷阱标注）：`assets/lmd2718-ns4168-wiring.html`（浏览器/filebrowser 打开）
- 硬件来源：淘宝「小智 DIY」音频模块（约 12 元，双芯片：LMD2718 + NS4168）

## 一、模块里是什么

| 芯片 | 角色 | 关键参数 |
|---|---|---|
| LMD2718（LinkMems LMD2718T261-OA1） | PDM 数字麦克风 | CLK 1–4.8 MHz，供电 1.62–3.6 V（约 750 µA），两线输出：CLK 进、DATA 出 |
| NS4168 | D 类功放 | 5W 单声道，I2S 数字输入（卖家宣传 NCN 防失真），板载 **1.25mm 2P 喇叭座**，配 4Ω 2W 喇叭 |
| HT33（丝印） | 3.3V 稳压芯片 | 板载 LDO（卖家/拆解说法，wiki 未提、未实测）——若属实则电源脚吃 5V 不烧麦，但默认仍按官方 wiki 接 3V3 |

注意：**这不是 INMP441+MAX98357A 的替代品**——麦克风从 I2S 换成了 PDM（少一根线、驱动不同），配对固件也不同。模块官方未公开内部原理图，模块内部走线以实物为准。

## 二、接线对照表（7 根）

| # | 模块脚（板丝印） | 表格名 | 方向 | ESP32-S3 | 用途 |
|---|---|---|---|---|---|
| 1 | CLK | CLK | ESP32 → 模块 | GPIO4 | PDM 麦克风时钟 |
| 2 | DATA | DATA | 模块 → ESP32 | GPIO5 | PDM 麦克风数据 |
| 3 | SDA | SDATA | ESP32 → 模块 | GPIO6 | I2S 数据（放音） |
| 4 | BCLK | BCLK | ESP32 → 模块 | GPIO7 | I2S 位时钟（放音） |
| 5 | LRCLK | LRCLK | ESP32 → 模块 | GPIO15 | I2S 帧时钟（放音） |
| 6 | VCC | **3V3** | — | **3V3** | 供电：官方 wiki 规定接 3V3（上电清单同）。卖家表另称「建议 5V 功率更大」，依赖板载 LDO 之说，未实测，不作默认 |
| 7 | GND | GND | — | GND | 共地，必接 |

**命名对照（板丝印 ≠ 官方表）**：板丝印 `SDA` = 官方 wiki 表 `SDA`（I2S 数据，非 I2C）；板丝印 `VCC` = 电源脚（**官方 wiki 规定 3V3**；卖家表写 5V，见错线第 3 条）。喇叭接板上 1.25mm 2P 白座，**绝不接 ESP32 的 GPIO**。

### 卖家接口定义表（商品页原文）

| 引脚名称 | 描述（原文） |
|---|---|
| CLK | 麦克风芯片时钟引脚（为麦克风提供同步工作时钟） |
| DATA | 麦克风数据输入引脚（传输麦克风采集的音频原始数据） |
| LRCLK | 功放芯片 I2S 左右声道帧时钟脚（区分左/右声道音频数据） |
| BCLK | 音频模块 I2S 位时钟引脚（同步 I2S 总线的单个数据位传输） |
| SDATA | 音频模块 I2S 串行数据输入引脚（向功放芯片传输解码后的音频数据） |
| 5V | 音频模块电源输入引脚（**建议 5V**，也可接 3.3V 但功率稍小） |
| GND | 音频模块接地/负极引脚（提供电路参考地，保障稳定工作） |

### 三条最容易接错的线

1. **模块丝印 `SDA` 是 I2S 数据线 → GPIO6，不是 I2C 的 SDA**。本方案无 I2C，别拿 ES8311 方案的习惯往这接。
2. **模块丝印 `CLK` 是 PDM 麦时钟 → GPIO4，不是功放的 BCLK**。板上两根时钟（CLK / BCLK）别互换。
3. **电源脚（丝印 VCC）按官方 wiki 接 3V3**——官方上电清单明确要求 3.3V 供电。卖家表称「建议 5V、功率更大」，前提是模块板载 HT33 LDO 属实（卖家/拆解说法，wiki 未提、未实测），要走 5V 先实测稳压输出。电源反接会损坏模块。

## 三、GPIO 用法冲突表（防混接）

这三套方案用的 GPIO 高度重叠但含义不同，**换方案 = 换接线 + 换固件，只换一头必坏**：

| 方案 | 麦克风 | 功放 | GPIO 用法 |
|---|---|---|---|
| **本模块**（Media Saber 固件） | LMD2718（PDM） | NS4168 | 麦 CLK=4 DATA=5；放音 SDA=6 BCLK=7 LRCLK=15 |
| 面包板 bread-compact-wifi（原版小智） | INMP441（I2S） | MAX98357A | 麦 WS=4 SCK=5 DIN=6；放音 DOUT=7 BCLK=15 LRCK=16 |
| ES8311 板 n16r8-audio（原版小智） | ES8311 | ES8311+NS4150B | MCLK=4 BCLK=5 WS=7 DOUT=6 DIN=8；I2C SDA=16 SCL=15 |

举例：GPIO4 在这里是麦时钟，在面包板方案里是麦的 WS，在 ES8311 方案里是 MCLK——同一根线三种含义。

## 四、固件

### 方案 A（推荐）：Media Saber 桌面小助手

官方配对固件，基于小智 ESP32 生态二次开发，保留小智语音、配网、OTA，另加数据看板（需配合它的服务端；只用语音功能可不管）。硬件要求 **ESP32-S3 N16R8**（16MB Flash + 8MB PSRAM）。

发布页：`https://github.com/xylplm/media-saber-public/releases/tag/esp32`

| 包 | 内容 | 烧法 |
|---|---|---|
| 合并固件包 | 解压后单个 `media-saber-esp32s3-ms-helper.bin` | 整包烧 `0x0`（推荐） |
| 分散固件包 | 5 个分区 + `flash_args` | 按下表逐段烧，或 `write_flash -z @flash_args` |

分散固件偏移：

| 地址 | 文件 | 说明 |
|---|---|---|
| 0x0 | bootloader.bin | 引导 |
| 0x8000 | partition-table.bin | 分区表 |
| 0xd000 | ota_data_initial.bin | OTA 初始数据 |
| 0x20000 | xiaozhi.bin | 应用固件 |
| 0x800000 | generated_assets.bin | 资源（字体/形象/音效），漏烧会丢 UI |

本机（armbian）烧录命令，串口 `/dev/ttyUSB0`、460800：

```bash
# 合并固件
/root/.hermes/tools/python-3.14.9+20261021-linux-arm64/bin/esptool \
  --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 media-saber-esp32s3-ms-helper.bin
```

**擦除影响**：合并固件覆盖全 flash（含 NVS）→ **原来的 WiFi 配网、授权信息全部清空，烧完必须重新配网**。想保留配网就不要用合并包，改用分散包且跳过 NVS 段。

### 方案 B：原版 xiaozhi-esp32 配此模块

原版的板型配置驱动的是 INMP441（I2S 麦）+ MAX98357A，与 PDM 麦驱动不匹配。直接把模块按本文接线表接到原版固件上，现象是**无声、麦克风无输入或唤醒失败**（Media Saber 官方 FAQ 原话）。要走原版小智必须自定义板级配置（I2S0 PDM RX），改造成本高于直接用方案 A。

## 五、屏幕（可选项）

Media Saber 完整方案含一块 TK020F1131 2.0 寸触摸屏（ST7789 / CST816），触摸走 `TP SDA → GPIO1`、`TP SCL → GPIO2`，SPI 屏线以官方 wiring 页为准。**纯语音可以先不接屏**，固件照常跑。

## 六、通电自查（3 分钟）

1. 万用表直流档：VCC 接 3V3 后，量 VCC 轨对 GND 应为 3.3 V 左右，且 3V3 与 GND 不短路。
2. 断电逐根核对 7 条线，重点第 1、2、3 条（方向和时钟别错）。
3. 烧合并固件后重新配网 → 先听提示音（验放音链路 3/4/5 + 供电 + 喇叭），再喊唤醒词（验 PDM 麦链路 1/2）。

## 七、按现象定位

| 现象 | 优先查 |
|---|---|
| 完全无声 | GPIO6（SDATA）、GPIO7（BCLK）、GPIO15（LRCLK）、供电（按 wiki 接 3V3）、喇叭 |
| 有提示音、喊唤醒词无反应 | GPIO4（CLK）、GPIO5（DATA），以及固件是否配对（方案 B 误接会这样） |
| 放音正常、自己说话它听不清 | GPIO5 方向接反（DATA 必须模块 → ESP32） |
| 电流声 / 沙沙声 | 共地不良；或 3V3 供电被拉低（大音量重启则改独立供电并共地） |
| 烧完不运行、串口无日志 | GPIO0 被压住进了下载模式（`boot:0x3 DOWNLOAD`） |
| 烧完要重新配网 | 正常现象：合并固件擦了 NVS |
