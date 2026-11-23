# 与编译机原件的比对

日期：2026-11-22　编译机：uu（局域网内 x86_64 机器，主机名 `uu`）

仓库里的固件与板型源码，逐个与 uu 上 `build/` 和 `main/boards/n16r8-audio/` 的当前文件比 sha256。**全部一致**才算无误，不一致的一律不推。

| 文件 | 大小 | 结果 | 本机 sha256 前 16 位 |
|---|---|---|---|
| `firmware/xiaozhi.bin` | 2,098,080 B | 一致 | `e092c0239d1b2485…` |
| `firmware/generated_assets.bin` | 395,910 B | 一致 | `835282913e7be21e…` |
| `firmware/bootloader.bin` | 15,536 B | 一致 | `0d9438399996f630…` |
| `firmware/partition-table.bin` | 3,072 B | 一致 | `4811619cacae08ef…` |
| `firmware/ota_data_initial.bin` | 8,192 B | 一致 | `7d2c7ac4888bfd75…` |
| `board/n16r8-audio/config.h` | 1,147 B | 一致 | `2e2ce6044390c16c…` |
| `board/n16r8-audio/config.json` | 132 B | 一致 | `dab5e65743d333b3…` |
| `board/n16r8-audio/n16r8_audio_board.cc` | 2,311 B | 一致 | `8144ea142e976fa2…` |
| `board/sdkconfig.board` | 670 B | 一致 | `eec16229cf033ef8…` |

## 产物时间戳（编译机上）

| 文件 | 生成时间 |
|---|---|
| `xiaozhi.bin` | 2026-11-22 06:04:47（uu 本地时区） |
| `generated_assets.bin` | 2026-11-22 06:02:27 |
| `bootloader.bin` | 2026-11-22 05:13:30 |
| `partition-table.bin` | 2026-11-22 05:13:12 |
| `ota_data_initial.bin` | 2026-11-22 05:13:12 |

## 复检方法（换机器后自己再验一遍）

```bash
# 在编译机上
cd /root/esp/xiaozhi-esp32
sha256sum build/xiaozhi.bin build/generated_assets.bin \
          build/bootloader/bootloader.bin build/partition_table/partition-table.bin \
          build/ota_data_initial.bin

# 在本仓库里
cd firmware && sha256sum xiaozhi.bin generated_assets.bin bootloader.bin partition-table.bin ota_data_initial.bin
```

两边的值逐个对上，才说明这份固件就是当时烧进板子的那一版。
