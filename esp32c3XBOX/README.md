# ESP32-C3 手柄桥

用一块 ESP32-C3 当"遥控器接收机"：Xbox 手柄走蓝牙连它，它把摇杆/按键翻译成
iBus 帧，从串口发给主控 F407。这样 F407 那边完全不用碰蓝牙，接一根线就能读
到 14 个通道。

```
Xbox 手柄 ──BLE──> ESP32-C3 ──UART 115200──> F407 (USART3)
                   Bluepad32                iBus 解包
```

为什么走 iBus 而不是自己定一套协议：航模/机器人圈子用得多，32 字节定长帧、
有帧头有校验和，F407 上一段几十行的解析就够，出问题也好抓。

## 硬件接线

| 信号 | C3 引脚 | 接到 |
| --- | --- | --- |
| iBus TX | GPIO4 | F407 的 USART3_RX（PB11） |
| GND | GND | 与 F407 共地 |
| 状态灯 | GPIO2 | 板载蓝灯，不用外接 |

两边都是 3.3 V 逻辑，直连即可，不用电平转换。

有两个引脚要绕开：**GPIO20/21 是 UART0 控制台**（启动日志从这儿出），
占了就会看到 `GPIO 20 and 21 are used as console UART I/O pins` 的告警，
所以 TX 用的是 GPIO4。

## 目录

```
main/
  main.c          入口：起任务，然后把主线程交给 Bluepad32 的事件循环
  my_platform.c   Bluepad32 平台回调，全工程只有它 include <uni.h>
  input.c/.h      手柄状态快照，自旋锁保护
  ibus.c/.h       组帧、校验和、143 Hz 发送、状态灯
sdkconfig.defaults  关键配置都在这里（VHCI、PAD 2、4 MB flash 等）
bluepad32/          第三方依赖，不入库，见下面"首次拉取"
```

## 环境

- ESP-IDF **v6.1.1**，target `esp32c3`，4 MB flash
- VS Code + ESP-IDF 扩展（Build / Flash / Monitor 都在扩展里点）
- 串口 115200（本项目实测 COM12）

命令行 `idf.py` 在这台机器上会报权限错误，跑不起来，直接用 VS Code 那套按钮
就行，效果一样。

## 首次拉取

`bluepad32/` 没有进版本库（357 MB，而且自带 .git），克隆完仓库要自己拉一次：

```bash
cd esp32c3XBOX
git clone --recursive https://github.com/ricardoquesada/bluepad32.git
```

BTstack 那个 DS3 补丁**不用打**：这版 bluepad32 里已经包含，再执行会提示
`patch does not apply`，属正常，跳过即可。

## 编译和烧录

VS Code 里依次 Build → Flash → Monitor。改过目录名或者动过 CMakeLists 之后，
建议先删掉 `build/` 再编——CMakeCache 里存的是绝对路径，路径一变就会报一堆
找不到文件的错。

## 关键配置

都在 `sdkconfig.defaults` 里，重要就这几条：

```ini
CONFIG_BT_ENABLED=y
CONFIG_BT_CONTROLLER_ONLY=y          # 只用控制器，主机栈交给 BTstack
CONFIG_BT_CTRL_HCI_MODE_VHCI=y       # 关键：走虚拟 HCI，不是 UART H4
CONFIG_BLUEPAD32_PLATFORM_CUSTOM=y   # 不开这个不会有自定义回调
CONFIG_BLUEPAD32_MAX_DEVICES=4
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192 # 蓝牙栈吃栈，给足
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
```

这个工程是从 ESP-IDF 的 **UHCI HCI-UART 示例**改过来的，原来那套
`CONFIG_BT_CTRL_HCI_MODE_UART_H4` 是"另一块板子当蓝牙主机"的用法，和
Bluepad32 冲突，必须换成 VHCI，否则手柄永远连不上。

## 日志怎么看

正常情况下会是这么个顺序：

```
I plat: Bluepad32 自定义平台启动
I plat: 开始扫描手柄
I plat: 蓝牙扫描: 开
I plat: 发现设备: Xbox Wireless Controller ac:8e:bd:.. cod=0x0508 rssi=-58
I plat: 手柄已连接: 0x3fc969a8
I plat: 手柄就绪: 0x3fc969a8
I plat: 轴 x=  18 y= -45 rx= -46 ry=-189 | dpad=00 btn=0000 misc=00 | grip=0
```

对着看三种情况：

- **没有"发现设备"**：手柄没进配对模式（按住顶部小圆键，Xbox 键快闪），
  或者被别的设备（电脑、手机）先连走了
- **一直刷"发现设备"但连不上**：加密握手没成，多半是两边密钥不一致
- **走到"手柄就绪"**：正常，接着看轴数据

有两条日志看着吓人但不用管：

```
Failed command: HCI_EVENT_COMMAND_COMPLETE: opcode = 0x0c05 - status=1
```

是 Set Event Mask Page 2，C3 的控制器不支持，Bluepad32 自己也没用上。

```
rssi 198 dBm
```

Bluepad32 把 RSSI 当无符号数打印了，`198 = 0xC6`，按有符号读是 **-58 dBm**。

## 踩过的坑

1. **GPIO21 发不出数据**：它和控制台 UART0 撞了，日志里那句
   `GPIO 20 and 21 are used as console UART I/O pins` 就是提示。改 GPIO4。

2. **开机就崩，`MEPC=0x00000000`**：平台结构体没填 `on_oob_event`，
   而 `uni_bt.c` 里会无条件调它，等于调地址 0。这个回调一定要填，哪怕里面
   什么都不干。

3. **第一次能连，第二次开机连不上**：之前每次上电都调
   `uni_bt_del_keys_unsafe()` 把配对键清了，但手柄那头还记着，两边对不上，
   握手就失败（日志里是 `Encryption failed -> abort`、`Reason=0x3e`）。
   现在不删了，两边密钥一起留着，开机直接重加密。

4. **7 ms 定时用 `vTaskDelayUntil` 直接 assert**：默认 tick 是 100 Hz，
   1 tick = 10 ms，`pdMS_TO_TICKS(7)` 算出来是 0，FreeRTOS 里的
   `assert(xTimeIncrement > 0U)` 就把板子挂了。改用 `esp_timer` 打点 +
   任务通知，周期和 tick 无关。

## 通道表

| 通道 | 用途 | 来源 |
| --- | --- | --- |
| CH0 | 转向 | 右摇杆 X |
| CH1 | 油门 | 左摇杆 Y（前推为正） |
| CH2 | 云台 J1 | 左摇杆 X |
| CH3 | 云台 J2 | 右摇杆 Y |
| CH4 | 云台 J3 | 十字键上下 |
| CH5 | 云台 J4 | LB / RB |
| CH6 | 使能 | START 按住 = 2000 |
| CH7 | 夹爪 | RT − LT |
| CH8–13 | 备用 | 固定 1500 |

范围统一是 1000–2000，中位 1500。手柄断线或 100 ms 没数据时，油门给 1000
（F407 认这个值是停车），其余回中。

## 还没做的

- F407 侧 iBus 解包还没写，现在只有 C3 在发
- 死区：摇杆静止时中心偏 10~20，建议 ±30 以内当 0
- `grip` 和按键只确认了字段，还没在实车上验过
- 拔电池测试：手柄断电后 200 ms 内 F407 必须切停车
