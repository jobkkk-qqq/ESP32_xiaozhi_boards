# LMD2718+NS4168 固件包（xiaozhi-esp32 2.6.0，板型 lmd2718-ns4168）

适用硬件：ESP32-S3-WROOM-1 **N16R8**（16 MB flash + 8 MB octal PSRAM）+ 双芯片音频模块（**LMD2718** PDM 数字麦 + **NS4168** I2S 数字功放，模块 VCC 接 **3V3**）+ 4Ω 2W 喇叭（接模块 1.25mm 2P 座）。

这是 2026-11-28 实机验收通过的版本：唤醒（你好小智）→ 云端对话 → 放音，全链路可用。

## 五个产物

| 文件 | 大小 | 烧写偏移 | 说明 |
|---|---|---|---|
| `bootloader.bin` | 15,536 B | `0x0` | 引导 |
| `partition-table.bin` | 3,072 B | `0x8000` | 分区表 |
| `ota_data_initial.bin` | 8,192 B | `0xd000` | OTA 初始数据 |
| `xiaozhi.bin` | 2,077,456 B | `0x20000` | 应用固件（含自定义状态灯逻辑） |
| `generated_assets.bin` | 395,910 B | `0x800000` | 唤醒模型等资源（**漏烧就没有唤醒词**） |

sha256 全表见 [VERIFY.md](VERIFY.md)。

## 烧录命令

```bash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 erase-flash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin \
  0x20000 xiaozhi.bin 0x800000 generated_assets.bin
```

- 只更新应用（保留已配的 WiFi）：跳过 erase-flash，只烧 `0x20000 xiaozhi.bin`。
- **erase-flash 会清掉 NVS** → 烧完要重新配网（手机连热点 `Xiaozhi-XXXX` → `http://192.168.4.1` → 选家里 WiFi）。
- 已在 xiaozhi.me 绑定过的板子（同一颗芯片），重新配网连上后服务器按 MAC 自动认回，**不需要再输验证码**。

## 固件内的自定义行为

- 状态灯（WS2812 @GPIO48，单颗，`CircularStrip` 子类覆写）：
  - 小智说话 = **绿慢闪**（0.8s 周期）；聆听 = **粉慢闪**；待机 = 熄灭
  - 配网 = 蓝闪 500ms；启动 = 蓝快闪；连接中 = 蓝常亮
  - 亮度 8/255（可改板型 `.cc` 里的 `LED_BRIGHT`）
- 唤醒词：`你好小智`（AFE WakeNet wn9s，模型在 assets 分区）
- 麦：LMD2718 PDM（CLK=GPIO4 / DATA=GPIO5）；放音：NS4168 I2S（SDA=6 / BCLK=7 / LRCLK=15）

## 注意

- 音频模块供电脚（丝印 VCC）接 **3V3**——官方 wiki 规定；卖家页称 5V 功率更大，依赖板载 LDO 之说，未实测前不要跟。
- 部分批次开发板的板载 RGB 在 **GPIO38** 而不是 48：烧完灯全黑、且电源/数据灯正常亮时，改 `config.h` 重编即可。
- 配套文档：仓库根目录 [`docs-lmd2718-ns4168-audio.md`](../../docs-lmd2718-ns4168-audio.md)（7 根接线逐根对照 + 按现象定位）。
