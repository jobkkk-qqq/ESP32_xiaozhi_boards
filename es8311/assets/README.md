# 语音提示音（源文件）

这里放的是 xiaozhi 的中文提示音源文件，**不是要单独烧录的东西**——它们在编译时被嵌入到 `xiaozhi.bin` 里。

## 为什么不需要单独烧

构建流程里 `scripts/gen_lang.py` 读取 `main/assets/locales/<lang>/*.ogg`，生成 `main/assets/lang_config.h`，每个文件声明成：

```c
extern const char ogg_0_start[] asm("_binary_0_ogg_start");
extern const char ogg_0_end[]   asm("_binary_0_ogg_end");
```

CMake 用 `EMBED_FILES` 把这些 `.ogg` 塞进应用镜像。所以提示音在 `xiaozhi.bin` 内部，与 assets 分区无关。

实测印证：

| 文件 | 内含 `OggS` 魔数次数 |
|---|---|
| `firmware/xiaozhi.bin` | **86** |
| `firmware/generated_assets.bin` | **0** |

assets 分区（`generated_assets.bin`）里只有三样：`font_noto_sans_common_14_1.bin`、`index.json`、`srmodels.bin`（唤醒词模型）。

## 中文提示音（`locales/zh-CN/`，16 个，80 KB）

| 文件 | 大小 | sha256 前 16 位 |
|---|---|---|
| `0.ogg` | 1,438 B | `cadc88f48d9ef7bc…` |
| `1.ogg` | 1,485 B | `4f47d7f6543dfd38…` |
| `2.ogg` | 1,250 B | `1560482e66c1ddcd…` |
| `3.ogg` | 1,503 B | `80e64ec8e33756fb…` |
| `4.ogg` | 1,634 B | `4dd1001918bb7e76…` |
| `5.ogg` | 1,512 B | `271012d6165c8801…` |
| `6.ogg` | 1,496 B | `0d352e834451ee2f…` |
| `7.ogg` | 1,652 B | `6a906b484c62284e…` |
| `8.ogg` | 1,473 B | `11d91766156da1e5…` |
| `9.ogg` | 1,421 B | `65dda65d4fc7c230…` |
| `activation.ogg` | 8,402 B | `4d42e1afaaec891e…` |
| `err_pin.ogg` | 3,538 B | `a408f312ba76ed50…` |
| `err_reg.ogg` | 6,747 B | `e4cec242920be018…` |
| `upgrade.ogg` | 2,847 B | `5c1d297e61c648e3…` |
| `welcome.ogg` | 3,493 B | `216abec67fae3895…` |
| `wificonfig.ogg` | 3,155 B | `1a2143fe9d818b91…` |

其中 `welcome.ogg` 是开机问候、`activation.ogg` 是激活码提示、`wificonfig.ogg` 是配网提示、`err_pin.ogg` / `err_reg.ogg` 是错误提示、`0.ogg`–`9.ogg` 是数字播报、`upgrade.ogg` 是升级提示。

## 通用音效（`common/`，5 个，24 KB）

| 文件 | 大小 | sha256 前 16 位 |
|---|---|---|
| `exclamation.ogg` | 1,663 B | `61d0a91d7658e62c…` |
| `low_battery.ogg` | 2,269 B | `a0d9eebf8b55db5f…` |
| `popup.ogg` | 1,148 B | `f9806e04bbbc7b49…` |
| `success.ogg` | 2,012 B | `c6bcb6322575df4d…` |
| `vibration.ogg` | 1,574 B | `576747b283d4fcfa…` |

`popup.ogg` 是那句短促的提示音（就是调试时听到的「叮咚」类音效）、`success.ogg`、`exclamation.ogg`、`vibration.ogg`、`low_battery.ogg`。

## 来源与校验

两个目录取自编译机 `uu:/root/esp/xiaozhi-esp32/main/assets/`，与本仓库同名文件逐个 sha256 比对**全部一致**。这些是 xiaozhi-esp32 上游自带的资源（项目 MIT 许可），放这里是为了让这套固件的构成完整可查，不是为了绕过上游分发。
