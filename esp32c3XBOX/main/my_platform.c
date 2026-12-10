/*
 * my_platform.c - Bluepad32 的平台层。
 *
 * 整个工程只有这一个文件 include <uni.h>。它的职责很单一：把 Bluepad32 的
 * 回调翻译成 input_t，塞给 input.c 那份快照。以后换手柄库、挂第二只手柄、
 * 改按键定义，都只动这里，ibus.c 不用知道蓝牙的存在。
 *
 * 下面这些回调里，只有 on_controller_data 是高频的（约 69 Hz），其余都是
 * 连接状态变化时才触发。
 */

#include <string.h>

#include <uni.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "input.h"

static const char* TAG = "plat";

static void my_platform_init(int argc, const char** argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

    ESP_LOGI(TAG, "Bluepad32 自定义平台启动");
}

/*
 * 蓝牙栈起来之后这里被调一次，任务是"开始找手柄"。
 * 这里可以直接用 *_unsafe 系列函数——on_init_complete 本来就在 BT 线程里，
 * 再走加锁版本反而容易锁自己。
 */
static void my_platform_on_init_complete(void)
{
    ESP_LOGI(TAG, "开始扫描手柄");

    uni_bt_start_scanning_and_autoconnect_unsafe();
    uni_bt_allow_incoming_connections(true);
}

/*
 * 扫到设备就报一声。以前这里什么都不打，出了连不上的问题根本分不清是
 * "没扫到"还是"扫到了没连上"，加了这行日志省了不少事。
 * 设备类型不在这里过滤，交给 Bluepad32 自己的 HID 白名单判断。
 */
static uni_error_t my_platform_on_device_discovered(bd_addr_t addr, const char* name, uint16_t cod,
                                                    uint8_t rssi)
{
    ESP_LOGI(TAG, "发现设备: %s %02x:%02x:%02x:%02x:%02x:%02x cod=0x%04x rssi=%d",
             (name != NULL) ? name : "(无名)", addr[5], addr[4], addr[3], addr[2], addr[1], addr[0],
             cod, rssi);

    return UNI_ERROR_SUCCESS;
}

// 链路建立，这时候握手还没走完，但已经可以认为"在线上"了
static void my_platform_on_device_connected(uni_hid_device_t* d)
{
    ESP_LOGI(TAG, "手柄已连接: %p", d);
    input_set_connected(true);
}

// 断开就立刻置位，发送任务看到它马上切到失联保护，不用等超时
static void my_platform_on_device_disconnected(uni_hid_device_t* d)
{
    ESP_LOGW(TAG, "手柄已断开: %p", d);
    input_set_connected(false);
}

// 握手完成，从这之后 on_controller_data 才有数据
static uni_error_t my_platform_on_device_ready(uni_hid_device_t* d)
{
    ESP_LOGI(TAG, "手柄就绪: %p", d);
    input_set_connected(true);

    return UNI_ERROR_SUCCESS;
}

/*
 * 主回调，手柄每发一帧就进来一次（实测约 69 Hz）。
 *
 * 只处理标准手柄，鼠标键盘直接跳过。轴的范围是 -512..511，扳机 0..1023。
 * 这里不做 iBus 量程换算——那是 ibus.c 的活，这层只管翻译成控制量。
 * ctl 里的指针在回调返回后就失效了，所以必须当场 copy 出来。
 */
static void my_platform_on_controller_data(uni_hid_device_t* d, uni_controller_t* ctl)
{
    ARG_UNUSED(d);

    if (ctl->klass != UNI_CONTROLLER_CLASS_GAMEPAD)
    {
        return;
    }

    const uni_gamepad_t* gp = &ctl->gamepad;

    input_t in = {
        .connected = true,
        .armed = (gp->misc_buttons & MISC_BUTTON_START) != 0,
        .dpad_up = (gp->dpad & DPAD_UP) != 0,
        .dpad_down = (gp->dpad & DPAD_DOWN) != 0,
        .shoulder_l = (gp->buttons & BUTTON_SHOULDER_L) != 0,
        .shoulder_r = (gp->buttons & BUTTON_SHOULDER_R) != 0,
        .steer = gp->axis_rx,
        .throttle = gp->axis_y, // 装车后如果前推变倒车，这里取负就行
        .j1 = gp->axis_x,
        .j2 = gp->axis_ry,
        .grip = gp->throttle - gp->brake,
        .stamp_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
    };

    // 调试用：每 100 帧打一行，约 0.8 s 一次，摇杆方向一眼能看出来
    static uint32_t s_log_div = 0U;
    if (++s_log_div >= 100U)
    {
        s_log_div = 0U;
        ESP_LOGI(TAG, "轴 x=%4d y=%4d rx=%4d ry=%4d | dpad=%02x btn=%04x misc=%02x | grip=%4d",
                 (int)gp->axis_x, (int)gp->axis_y, (int)gp->axis_rx, (int)gp->axis_ry, (unsigned)gp->dpad,
                 (unsigned)gp->buttons, (unsigned)gp->misc_buttons, (int)(gp->throttle - gp->brake));
    }

    input_update(&in);
}

// 平台属性一律用 Bluepad32 的默认值
static const uni_property_t* my_platform_get_property(uni_property_idx_t idx)
{
    ARG_UNUSED(idx);

    return NULL;
}

/*
 * 这个回调看着没用，但必须填。
 * uni_bt.c 里 update_scanning_state() 会无条件调用平台的 on_oob_event，
 * 留空就是调地址 0，现象是 MEPC=0x0 的 Instruction access fault，
 * 而且崩在开机扫描那一下，很容易误以为是蓝牙栈坏了。
 */
static void my_platform_on_oob_event(uni_platform_oob_event_t event, void* data)
{
    if (event == UNI_PLATFORM_OOB_BLUETOOTH_ENABLED)
    {
        ESP_LOGI(TAG, "蓝牙扫描: %s", ((uintptr_t)data != 0U) ? "开" : "关");
    }
}

struct uni_platform* get_my_platform(void)
{
    static struct uni_platform plat = {
        .name = "robotmini_c3",
        .init = my_platform_init,
        .on_init_complete = my_platform_on_init_complete,
        .on_device_discovered = my_platform_on_device_discovered,
        .on_device_connected = my_platform_on_device_connected,
        .on_device_disconnected = my_platform_on_device_disconnected,
        .on_device_ready = my_platform_on_device_ready,
        .on_controller_data = my_platform_on_controller_data,
        .get_property = my_platform_get_property,
        .on_oob_event = my_platform_on_oob_event,
    };

    return &plat;
}
