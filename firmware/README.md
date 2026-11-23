# 固件产物

这是最终烧进板子、实测能唤醒、能对话的那一版。不是示例、不是占位。

| 项 | 值 |
|---|---|
| 项目 | xiaozhi-esp32 **2.6.0**（commit `4de00ae`，2026-11-14） |
| ESP-IDF | v6.1 |
| target | esp32s3（ESP32-S3-WROOM-1 N16R8，16 MB flash + 8 MB octal PSRAM） |
| 板型 | 自建 `n16r8-audio`（源码在 `../board/`） |
| 烧录参数 | `--flash-mode dio --flash-size 16MB --flash-freq 80m --baud 460800` |
| 编译机 | x86_64 8 核 14 GB（RK3399 那台内存不够，会 OOM 被杀） |

## 文件

| 文件 | 大小 | sha256 |
|---|---|---|
| `xiaozhi.bin` | 2,098,080 B | `e092c0239d1b24850869dbb641b6ff009b2a6e4ba6a52c198f5d3e4c778f9e01` |
| `generated_assets.bin` | 395,910 B | `835282913e7be21e1d5cd5dc391d1d8432b9618cf0fe24fb8ea91d08d767fd31` |
| `bootloader.bin` | 15,536 B | `0d9438399996f6304f4e973c4f34d58bc8ea36c83dd9064da667887a302f3a94` |
| `partition-table.bin` | 3,072 B | `4811619cacae08ef2e0e71b7220c6033a346ca5da7ca179082408c963ef530b5` |
| `ota_data_initial.bin` | 8,192 B | `7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f` |

## 烧录

```bash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 erase-flash
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin \
  0x20000 xiaozhi.bin 0x800000 generated_assets.bin
```

烧完**手按 RST**（这块板的 RTS 自动复位拉不起应用）。

## 两个前提

1. **`generated_assets.bin` 必须烧**（偏移 `0x800000`）。唤醒模型 `srmodels.bin` 在这个分区里，只烧 `xiaozhi.bin` 的结果是 `detector: none`，喊不动。
2. **烧录前手动 `erase-flash`**。分区表从旧固件切过来时残留的 ota_data 会导致启动异常。

## 校验

烧完看串口，以下同时出现才算通：

```
MODEL_LOADER: Successfully load srmodels
AFE_CONFIG: Set WakeNet Model: wn9s_nihaoxiaozhi
AfeAudioEngine: Initialized FD AFE, detector: WakeNet, feed: 512
```

详细的接线、编译步骤、七个坑见 [`../docs/06-esp32-xiaozhi-firmware.md`](../docs/06-esp32-xiaozhi-firmware.md)。
