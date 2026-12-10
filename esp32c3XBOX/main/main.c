/*
 * 程序入口。
 * 起 iBus 发送任务，然后把当前线程交给 Bluepad32 的事件循环。
 * 手柄回调（包括 on_controller_data）都在那个循环里跑，真正同时工作的
 * 只有两个任务：主线程（蓝牙）和 ibus 任务（143 Hz 发串口），中间靠 input.c
 * 里那份 32 字节快照传递数据。
 */

#include <btstack_port_esp32.h>
#include <btstack_run_loop.h>
#include <uni.h>

#include "sdkconfig.h"

#include "ibus.h"
#include "input.h"

// 没开这个选项的话 Bluepad32 根本不会回调自定义平台，编译期就拦下来
#ifndef CONFIG_BLUEPAD32_PLATFORM_CUSTOM
#error "必须开启 CONFIG_BLUEPAD32_PLATFORM_CUSTOM（见 sdkconfig.defaults）"
#endif

// 定义在 my_platform.c
struct uni_platform* get_my_platform(void);

void app_main(void)
{
    input_init();
    ibus_init();
    ibus_start();

    // 先把 BTstack 的 VHCI 通道配好，再交给 Bluepad32
    btstack_init();

    uni_platform_set_custom(get_my_platform());

    uni_init(0 /* argc */, NULL /* argv */);

    // 进事件循环后不返回，手柄事件都在这里被分发
    btstack_run_loop_execute();
}
