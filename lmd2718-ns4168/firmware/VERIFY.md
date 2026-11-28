# 与编译机原件的比对（lmd2718-ns4168）

日期：2026-11-28　编译机：uu（192.168.1.129，x86_64，ESP-IDF v6.1）
构建目录：`/root/esp/xiaozhi-esp32/build-lmd2718/`

仓库 `firmware/lmd2718-ns4168/` 里的五个产物，与编译机当日构建产物逐个 sha256 比对：**五个全部一致**（当日 scp 回传后即刻双侧比对，本表哈希为入库时的本地复算值）。

## sha256 全表（入库时复算）

| 文件 | 大小 (B) | sha256 |
|---|---|---|
| `bootloader.bin` | 15,536 | `4612e67eb6540aef038181288838453bad40c7992c7daed549a61b1d1f54d98f` |
| `partition-table.bin` | 3,072 | `4811619cacae08ef2e0e71b7220c6033a346ca5da7ca179082408c963ef530b5` |
| `ota_data_initial.bin` | 8,192 | `7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f` |
| `xiaozhi.bin` | 2,113,664 | `d0564ad1502527ab4a1e6ea3f56b1c64dbbe0b7ee75616e74a997b9d6b45e1ab` |
| `generated_assets.bin` | 395,910 | `835282913e7be21e1d5cd5dc391d1d8432b9618cf0fe24fb8ea91d08d767fd31` |

## 烧录链验证

- 本表 `xiaozhi.bin` 为 **2026-11-28 第三次构建**（play_url 播放器 + 自定义灯效），已烧入实机 app 段 @0x20000，esptool 分段哈希校验通过，启动验证干净。
  - 灯效规格（沿用 es8311 一代板用户定制，参数逐字恢复）：亮度 8/1、慢闪 0.8s 周期、说话/通知/升级=绿慢闪、聆听=粉慢闪、待机=熄灭、配网/启动/连接=蓝色系；`LmdLedStrip : CircularStrip` 覆写 `OnStateChanged`，GPIO48 单颗。
  - 第二次构建（`739997ae…`）的 GetLed 只是标准 SingleLed 默认灯效，未含定制规格，已替换。
  - 相对首版（`3bb2a2c9…`，2,077,456 B）新增：设备端 MCP 工具 `self.player.play_url` / `self.player.stop`（minimp3 拉流解码，拉流打开并确认 HTTP 200 后工具才返回成功）；板载 WS2812 LED（`GetLed()` 覆写，GPIO48，首版漏配导致彩虹灯不亮）。
- 首版 `xiaozhi.bin`（`3bb2a2c9…`）于 2026-11-28 上午烧入实机，端到端验收（唤醒/对话/放歌）通过；入库版本现已被第二次构建替换。
- 同日做过一次**全片擦除 + 五件套完整重烧**，五段全部 `Hash of data verified`，烧后 `boot:0x8` 正常引导。

## 复检方法（换机器后自己再验一遍）

```bash
# 在编译机上（构建目录）
cd /root/esp/xiaozhi-esp32/build-lmd2718
sha256sum xiaozhi.bin generated_assets.bin \
          bootloader/bootloader.bin partition_table/partition-table.bin \
          ota_data_initial.bin

# 在本仓库
cd firmware/lmd2718-ns4168 && sha256sum *.bin
```

两边逐个对上，说明这份固件就是当时验收通过的那一版。
