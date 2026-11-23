# 补丁

只有一处补丁：在 xiaozhi-esp32 的板型列表里注册自建板型 `n16r8-audio`。改动 7 行，两个文件。

| 文件 | 改动 |
|---|---|
| `main/Kconfig.projbuild` | 新增 `config BOARD_TYPE_N16R8_AUDIO`（3 行） |
| `main/CMakeLists.txt` | 新增 `elseif(CONFIG_BOARD_TYPE_N16R8_AUDIO)` 分支（4 行） |

基线：xiaozhi-esp32 **2.6.0**，commit `4de00ae`（2026-11-14）。

## 应用

```bash
cd /path/to/xiaozhi-esp32
git checkout 4de00ae          # 先对齐基线
git apply 0001-register-n16r8-audio-board.patch
cp ../homelab-notes/board/n16r8-audio -r main/boards/   # 板型源码
cp ../homelab-notes/board/sdkconfig.board .             # 板型配置
cp sdkconfig.board sdkconfig
idf.py set-target esp32s3 && idf.py build
```

## 已验证

不只看内容对不对，实际跑过一遍：

```bash
git show 4de00ae:main/Kconfig.projbuild > main/Kconfig.projbuild   # 取基线原版
git show 4de00ae:main/CMakeLists.txt    > main/CMakeLists.txt
patch -p1 --dry-run < 0001-register-n16r8-audio-board.patch        # 无冲突
patch -p1 < 0001-register-n16r8-audio-board.patch
```

打完后两个文件与编译机（uu）上实际在用的工作区文件 **sha256 完全一致**。所以这个补丁就是构成当前固件的那一份，不是事后凭回忆补写的。

## 为什么不用「照抄某个官方板型」

官方板型都带屏和摄像头。裸板套用会在启动时初始化不存在的 ILI9341，占掉 PSRAM 池。自建板型不重写 `GetDisplay()` / `GetCamera()` 就走基类默认的 `NoDisplay` 和 `nullptr`，这才是「无屏」的正确做法。
