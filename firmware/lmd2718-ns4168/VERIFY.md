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
| `xiaozhi.bin` | 2,077,456 | `3bb2a2c9c235d4778cf4669b11d1d8863a64ca285db6bf19ac34680a7eeec6c3` |
| `generated_assets.bin` | 395,910 | `835282913e7be21e1d5cd5dc391d1d8432b9618cf0fe24fb8ea91d08d767fd31` |

## 烧录链验证

- 本表 `xiaozhi.bin` 于 2026-11-28 烧入实机（app 段 @0x20000，esptool 分段哈希校验通过，40+ 秒写入），实机随后通过端到端验收（唤醒/对话/放歌）。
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
