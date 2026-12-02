# cherry-mw5500-macos-fix

修复 CHERRY MW5500 鼠标的 2.4G 接收器在 macOS 上**每隔几秒卡死一次**的问题。
Fix for the CHERRY MW5500 2.4G dongle **freezing every few seconds on macOS**.

[English](#english) below.

## 现象

- MW5500 通过 2.4G 接收器连接 Mac，光标每隔 3 到 4 秒卡死将近 1 秒，周而复始。
- 同一套鼠标和接收器接到 Windows 上完全正常。
- 换 USB 口、直连机身、换集线器、关掉鼠标电源都没有改善。
- 回报率实测只有 125 Hz，而不是标称的 8000 Hz。

## 原因

接收器（USB ID `046a:0133`，固件 1.56）在 USB 枚举完成后，会等待主机向它的**键盘接口**发送一次标准的键盘指示灯输出报告（HID `SET_REPORT`，Output，Report ID 1，接口 1）。

- Windows 在识别任何键盘时都会发送这个报告，所以一切正常。
- macOS 不会主动向这个接口发送，固件等待约 3.5 秒后自行重启并重新枚举，如此无限循环。

每次重启时接收器会从 USB 总线上消失约 0.2 秒，加上鼠标重新建立无线链路的时间，用户感受到的就是每 3.7 秒卡一下。

这个行为很可能是某次固件升级引入的：有用户反馈在 Windows 上用 CHERRY Fusion 升级固件之前，同一个接收器在 Mac 上是正常的。

## 修复

`mw5500-keepalive` 是一个很小的后台程序。它监听接收器的出现（开机、唤醒、重新插拔），每次都补发一次上述报告，内容是"所有指示灯熄灭"。

- 只发送 HID 规范里的标准请求，不涉及任何厂商私有指令。
- 不修改鼠标或接收器的固件和设置。
- 不需要 `sudo`，不需要"输入监控"权限。

修复后接收器不再掉线，回报率恢复到 8000 Hz。

### 安装

需要 Xcode 命令行工具和 Homebrew 的 libusb：

```bash
brew install libusb
```

```bash
git clone https://github.com/abmfy/cherry-mw5500-macos-fix.git && cd cherry-mw5500-macos-fix && ./install.sh
```

`install.sh` 会编译程序，安装到 `~/Library/Application Support/mw5500-keepalive/`，并注册一个登录时自动启动的 LaunchAgent（`local.mw5500-keepalive`）。libusb 是静态链接的，安装之后不再依赖 Homebrew。

### 卸载

```bash
./uninstall.sh
```

### 只想临时试一下

```bash
make && ./mw5500-keepalive
```

程序在前台运行，按 Ctrl-C 退出。退出后接收器会保持正常，直到下一次重新枚举。

## 怎么确认你遇到的是同一个问题

在终端运行下面的命令，它会列出最近一分钟里接收器被系统重新识别的时间点：

```bash
/usr/bin/log show --last 1m --style compact --predicate 'process == "icdd" AND eventMessage CONTAINS "MW5500" AND eventMessage CONTAINS "Added"' | awk 'NR>1{print $2}'
```

如果输出是一串间隔约 3.7 秒的时间，就是这个问题。正常情况下应该没有输出。

## 已排除的原因

排查时逐一验证过，下面这些都**不是**原因，不必再试：

| 猜测 | 结论 |
|---|---|
| 2.4G 无线干扰、Wi-Fi、蓝牙 | 不是。掉线间隔固定，且是整个 USB 设备消失 |
| USB 口、显示器集线器、转接头 | 不是。换口和直连机身完全一样 |
| 8000 Hz 回报率过高 | 不是。故障时实际只有 125 Hz |
| macOS 主动挂起或断开设备 | 不是。系统日志里没有任何相关操作，设备也不支持 USB 链路省电 |
| 缺少 `SET_IDLE` 请求 | 不是。补发后照样重启 |
| 厂商私有接口没有程序读取 | 不是。打开并监听后照样重启 |
| 鼠标本体、无线链路、配对 | 不是。鼠标关机后接收器照样循环重启 |

## 测试环境

- CHERRY MW5500，接收器 USB ID `046a:0133`，`bcdDevice` 1.56
- macOS 27.2，Apple 芯片

其他固件版本和 CHERRY 的其他型号没有测试过。如果你的设备 USB ID 不同但症状一样，可以改 `mw5500_keepalive.c` 开头的 `VID` / `PID` 试试，欢迎提 issue 反馈结果。

## 根治

这是固件的问题，应该由 CHERRY 在固件里修掉：不要把"收到键盘 LED 报告"当作主机就绪的条件。如果你也遇到了，建议同时向 CHERRY 售后反馈。

---

## English

### Symptoms

- With the 2.4G dongle plugged into a Mac, the MW5500 cursor freezes for almost a second every 3 to 4 seconds, forever.
- The same mouse and dongle work fine on Windows.
- Changing USB ports, plugging straight into the Mac, using a different hub, or switching the mouse off makes no difference.
- The measured polling rate is only 125 Hz instead of the advertised 8000 Hz.

### Root cause

After USB enumeration, the dongle (USB ID `046a:0133`, firmware 1.56) waits for the host to send a standard keyboard LED output report to its **keyboard interface** (HID `SET_REPORT`, Output, Report ID 1, interface 1).

- Windows sends this report to every keyboard it enumerates, so everything works.
- macOS does not send it to this interface. After about 3.5 seconds the firmware resets itself and re-enumerates, in an endless loop.

Each reset takes the dongle off the bus for roughly 0.2 s, plus the time the mouse needs to re-establish its radio link. The result is a freeze every 3.7 seconds.

This behaviour was probably introduced by a firmware update: the dongle reportedly worked on macOS before its firmware was updated with CHERRY Fusion on Windows.

### The fix

`mw5500-keepalive` is a tiny background program. It watches for the dongle to appear (boot, wake, replug) and sends that report once each time, with all LEDs off.

- It only sends a standard HID request. No vendor-specific commands.
- It does not change any firmware or settings on the mouse or dongle.
- No `sudo` and no Input Monitoring permission required.

With the fix the dongle stays connected and the polling rate returns to 8000 Hz.

### Install

You need the Xcode command line tools and libusb from Homebrew:

```bash
brew install libusb
```

```bash
git clone https://github.com/abmfy/cherry-mw5500-macos-fix.git && cd cherry-mw5500-macos-fix && ./install.sh
```

`install.sh` builds the program, copies it to `~/Library/Application Support/mw5500-keepalive/`, and registers a LaunchAgent (`local.mw5500-keepalive`) that starts at login. libusb is linked statically, so Homebrew is not needed afterwards.

To uninstall, run `./uninstall.sh`. To try it without installing, run `make && ./mw5500-keepalive` and press Ctrl-C to quit.

### Check whether you have this problem

```bash
/usr/bin/log show --last 1m --style compact --predicate 'process == "icdd" AND eventMessage CONTAINS "MW5500" AND eventMessage CONTAINS "Added"' | awk 'NR>1{print $2}'
```

A list of timestamps about 3.7 seconds apart means you have it. A healthy dongle prints nothing.

### Things that are not the cause

All of these were tested and ruled out: 2.4G / Wi-Fi / Bluetooth interference, the USB port or hub, the 8000 Hz polling rate, macOS suspending the device, a missing `SET_IDLE` request, nobody reading the vendor interfaces, and the mouse itself (the dongle keeps resetting with the mouse switched off).

### Tested on

CHERRY MW5500, dongle `046a:0133` with `bcdDevice` 1.56, macOS 27.2 on Apple silicon. Other firmware versions and other CHERRY models are untested. Issues with results from other devices are welcome.

### The real fix

This is a firmware bug and should be fixed by CHERRY: the firmware should not treat a keyboard LED report as the signal that the host is ready. If you are affected, please report it to CHERRY support as well.

## License

MIT
