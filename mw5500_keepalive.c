// mw5500-keepalive
//
// CHERRY MW5500 的 2.4G 接收器（USB 046a:0133，固件 1.56）在枚举后会等待主机向它的
// 键盘接口发送一次标准的键盘 LED 输出报告（HID SET_REPORT, Output, Report ID 1）。
// Windows 在识别键盘时总会发送这个报告；macOS 不会主动发，于是固件约 3.5 秒后自行重启，
// 无限循环，表现为鼠标每隔几秒卡死一次。
//
// 本程序常驻后台，每当接收器出现（插入、唤醒、重新枚举）就补发一次该报告。
// 只发送 HID 规范里的标准请求，内容是"所有键盘指示灯熄灭"，不涉及任何厂商私有指令。
//
// 编译（静态链接 libusb，生成的程序不依赖 Homebrew）：
//   cc -O2 mw5500_keepalive.c -I/opt/homebrew/include/libusb-1.0 /opt/homebrew/lib/libusb-1.0.a \
//      -framework IOKit -framework CoreFoundation -framework Security -o mw5500-keepalive
#include <libusb.h>
#include <signal.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define VID 0x046a
#define PID 0x0133
#define KEYBOARD_INTERFACE 1
#define LED_REPORT_ID 1

static volatile sig_atomic_t running = 1;
static volatile int pending = 0;

static void on_signal(int s) { (void)s; running = 0; }

static void logline(const char *msg) {
    char ts[32];
    time_t t = time(NULL);
    strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", localtime(&t));
    printf("%s %s\n", ts, msg);
    fflush(stdout);
}

static int LIBUSB_CALL on_hotplug(libusb_context *ctx, libusb_device *dev,
                                  libusb_hotplug_event ev, void *ud) {
    (void)ctx; (void)dev; (void)ud;
    if (ev == LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED) pending = 1;
    return 0;
}

// 发送"键盘指示灯全灭"的标准输出报告。成功返回 1。
static int send_led_report(libusb_context *ctx) {
    libusb_device_handle *h = libusb_open_device_with_vid_pid(ctx, VID, PID);
    if (!h) return 0;
    unsigned char report[2] = {LED_REPORT_ID, 0x00};
    int r = libusb_control_transfer(h, 0x21 /* 主机->接口, class */, 0x09 /* SET_REPORT */,
                                    (0x02 << 8) | LED_REPORT_ID /* Output */, KEYBOARD_INTERFACE,
                                    report, sizeof report, 500);
    libusb_close(h);
    return r == (int)sizeof report;
}

int main(void) {
    libusb_context *ctx;
    if (libusb_init(&ctx)) { logline("libusb 初始化失败"); return 1; }
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);

    libusb_hotplug_callback_handle cb;
    int r = libusb_hotplug_register_callback(ctx, LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED,
                                             LIBUSB_HOTPLUG_ENUMERATE, VID, PID,
                                             LIBUSB_HOTPLUG_MATCH_ANY, on_hotplug, NULL, &cb);
    if (r != LIBUSB_SUCCESS) { logline("无法注册热插拔监听"); return 1; }
    logline("已启动，等待 MW5500 接收器");

    while (running) {
        struct timeval tv = {1, 0};
        libusb_handle_events_timeout_completed(ctx, &tv, NULL);
        if (!pending) continue;
        pending = 0;
        int ok = 0;
        // 设备刚出现时可能还没准备好，短暂重试；必须赶在固件 3.5 秒的重启期限之前。
        for (int i = 0; i < 20 && running && !ok; i++) {
            ok = send_led_report(ctx);
            if (!ok) usleep(100000);
        }
        logline(ok ? "接收器出现，已补发键盘 LED 报告" : "接收器出现，但报告发送失败");
    }
    libusb_hotplug_deregister_callback(ctx, cb);
    libusb_exit(ctx);
    logline("已退出");
    return 0;
}
