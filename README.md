# CubeDevice v0.1.0

## Verified Windows / Arduino setup (2026-09-15)

### Development board

- Board: Waveshare **ESP32-S3-DEV-KIT-N32R16V** (`ESP32-S3-WROOM-2-N32R16V`)
- Flash: **32 MB**, Octal SPI / OPI mode
- PSRAM: **16 MB**, OPI PSRAM
- USB: one USB Type-C connector connected through the onboard CH334 USB hub
- Vendor reference: <https://docs.waveshare.net/ESP32-S3-DEV-KIT-N8R8/>
- Hardware datasheets are stored in `datasheets/`.

Connecting the board creates two independent serial ports. The port whose
Windows name contains `ESP32 Family Device`, `Espressif`, or
`USB JTAG/serial debug unit` is the ESP32-S3 native USB port. The other port is
the onboard CH343 USB-to-UART interface. Both support firmware upload. The
verified initial setup used the native USB port (COM7 on this PC); COM numbers
are assigned by Windows and may be different on another computer.

### Arduino IDE configuration

- ESP32 platform: **esp32 by Espressif Systems 3.3.11**
- Board: **ESP32S3 Dev Module**
- CPU Frequency: **240MHz (WiFi)**
- Flash Mode: **OPI 80MHz**
- Flash Size: **32MB (256Mb)**
- PSRAM: **OPI PSRAM**
- USB Mode: **Hardware CDC and JTAG**
- USB CDC On Boot: **Enabled**
- Upload Mode: **UART0 / Hardware CDC**
- Partition Scheme: **32M Flash (13MB APP/6.75MB SPIFFS)**
- Upload Speed: **921600**
- Erase All Flash Before Sketch Upload: **Disabled**

Required Arduino libraries:

- **Adafruit NeoPixel 1.15.5**
- **arduinoFFT 2.0.4**

The first compilation, or the first compilation after changing Flash/PSRAM
options, can take several minutes because Arduino rebuilds the ESP32 core.
Subsequent builds with unchanged settings should use the build cache.

Verified compile result with the configuration above:

```text
Sketch uses 970530 bytes (7%) of program storage space. Maximum is 13107200 bytes.
Global variables use 60996 bytes (18%) of dynamic memory, leaving 266684 bytes for local variables. Maximum is 327680 bytes.
```

### First-upload safety boundary

Perform the first firmware upload with the LCD and all external hardware
disconnected. Open Serial Monitor at **115200 baud**, choose `Newline` or
`Both NL & CR`, and run `help`, `pins`, `status`, and `imu`. An IMU fault is
expected when the IMU is disconnected. The current display implementation is a
serial mock and does not drive the physical LCD.

The current 3.4-inch panel is `XC034BWV8724ANT` (480x480, ST7701S,
3-wire SPI configuration plus 18-bit RGB data). Its backlight requires a
separate constant-current driver at approximately **15 V / 40 mA**. Never
connect the LCD backlight pins directly to USB, 5 V, 3.3 V, or an ESP32 GPIO.
On the N32R16V board, GPIO47 and GPIO48 have 1.8 V high-level output and must
not be treated as normal 3.3 V LCD outputs.

ESP32-S3 六面桌面方块原型。打开 `CubeDevice/CubeDevice.ino` 即为 Arduino 工程。真实 LCD 完全未实现；天气明确使用合成 mock；未配置的硬件不会被驱动。

验证结果：Arduino-ESP32 3.3.11 下默认配置和启用麦克风/按钮的测试配置均编译成功；147 项逻辑检查与 5 项 GPIO 编译保护检查通过。尚未烧录或执行本轮实板测试。

## 快速开始

1. Arduino IDE 开发板管理器安装 **esp32 by Espressif Systems 3.3.11**；选择 **ESP32S3 Dev Module**。
2. 库管理器安装 **Adafruit NeoPixel 1.15.5** 和 **arduinoFFT 2.0.4**。不需要 MPU6050 库。
3. 查看 `CubeDevice/Config.h`，核对实际接线。默认仅启用 IMU、灯环、蜂鸣器。麦克风、按钮、编码器全部 `-1`。
4. 可选：将 `Secrets.example.h` 复制为 `Secrets.h`，在本机填写 Wi-Fi、手动位置。没有该文件也能编译和运行本地功能；示例没有密钥。
5. 编译。**上传前核对模块完整后缀、Flash 模式/容量、PSRAM、USB 串口连接方式**。编译目标的默认存储配置不代表 WROOM-2 实物配置。
6. 串口 115200，行尾选 Newline 或 Both NL & CR。输入 `help`、`status`。不等待串口连接；错过启动信息后用 `pins`、`imu`、`status` 重查。

本次构建记录见 `docs/BUILD_REPORT.md`。本地可复现：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -ConfiguredPins
tools\test_host.cmd
python tools/test_config.py
```

`-ConfiguredPins` 只在 `.build` 创建编译用副本，启用麦克风 12/13/14、按钮 15/16/17/18；**这不是实际接线建议，也不会修改正式 Config 或上传固件**。本机工具链和库位于 `.tools`，不修改用户 Arduino IDE。若在另一台机器运行，正常安装 CLI/核心/库，或修改 `.tools/arduino-cli.yaml` 中绝对路径。

Windows Xtensa 工具链不兼容部分中文路径和过长路径。本脚本检测到中文目录时，会在 `%TEMP%/CD<路径哈希>` 创建较短的英文构建副本（源码、隔离工具链、库），再把编译日志与产物复制回工程 `.build`。不会移动或删除原工程。直接使用 Arduino IDE 时，保持开发板包安装路径和编译缓存路径为较短的英文目录即可。

## 软件架构与文件

```text
CubeDevice.ino → CubeApp（唯一组合根，拥有各模块）
  IMU → OrientationManager → CubeFace
  Config::FACE_MODES + ModeManager → AppMode → exit/enter 回调
  InputManager / EncoderInput → TimerService / NetworkManager / 软件睡眠
  AudioInput → AudioVisualizer → LedRing
  NetworkManager → TimeService / WeatherService
  所有业务状态 → DisplayModel → DisplayManager（Serial mock）
```

模块间不互相调用，协调与生命周期集中于 `CubeApp`。没有应用自建 FreeRTOS 任务。I2S DMA、Wi-Fi 和 SNTP 使用 SDK 内部服务。

| 文件组 | 职责 |
|---|---|
| `CubeDevice.ino`, `CubeApp.h/.cpp` | 初始化、调度、输入交互、模式生命周期、Serial 命令 |
| `Types.h`, `Config.h`, `Secrets.example.h`, `Credentials.h` | 类型、集中配置、私密配置隔离 |
| `IMU.h/.cpp` | MPU6500 寄存器配置、回读验证、采样、故障重试 |
| `OrientationManager.h/.cpp` | 重力、主轴优势、迟滞、运动屏蔽、300 ms 连续稳定确认 |
| `ModeManager.h/.cpp` | 独立映射、严格 exit→change→enter、POWER 软件睡眠 |
| `InputManager.h/.cpp`, `DebouncedButton.cpp` | 低电平按钮去抖、单次按下、预留长按事件 |
| `EncoderInput.h/.cpp`, `TimerService.h/.cpp` | 编码器抽象、倒计时四状态与一次性完成事件 |
| `Buzzer.h/.cpp`, `LedRing.h/.cpp` | 有时限音调、LEDC、封装 NeoPixel 的灯效接口 |
| `AudioInput.h/.cpp`, `AudioVisualizer.h/.cpp` | 零等待 PCM、RMS、去 DC、Hann、FFT、对数频段、连续频率色相 |
| `NetworkManager.h/.cpp`, `TimeService.h/.cpp`, `WeatherService.h/.cpp` | 手动异步连接、SNTP、天气 mock 与最近成功缓存 |
| `DisplayManager.h/.cpp`, `Log.h/.cpp` | 值类型显示模型、串口渲染、有界日志队列 |
| `tests/`, `tools/` | 实际逻辑模块的主机测试、固件编译脚本、隔离工具链下载辅助 |
| `docs/` | 构建证据、第一轮联调、待确认事项 |

## 临时 GPIO 与面映射

| 信号 | 默认 GPIO | 状态 |
|---|---:|---|
| MPU SDA / SCL | 8 / 9 | 已验证的临时引脚；0x68、WHO_AM_I=0x70 |
| 灯环 DATA | 4 | 已验证的临时引脚；16 灯、GRB、800 kHz |
| 无源蜂鸣器 | 5 | 已验证的临时引脚；LEDC |
| POWER / WIFI / A / B | -1 / -1 / -1 / -1 | 禁用；可由 `press` 命令注入事件 |
| 编码器 A / B | -1 / -1 | 仅抽象输入，型号确定后实现适配器 |
| 麦克风 SCK / WS / SD | -1 / -1 / -1 | 禁用；三个引脚必须一起配置且不冲突 |
| IMU INT | -1 | 预留，第一版不使用 |
| LCD / 背光 | 无分配 | Serial mock，不驱动任何 LCD GPIO |

Config 编译期拒绝重复 GPIO 和保留脚（启动配置、USB、UART、WROOM-2 Flash/PSRAM）。未来 LCD pin map 必须结合开发板原理图重新核对。L/R 是麦克风硬件绑带，不消耗 MCU GPIO；当前预期 GND/左槽仍需型号确认。

**临时面映射：** +Z→TIMER、-Z→SLEEP、+X→AUDIO_VISUALIZER、-X→CLOCK、+Y→IDLE_A、-Y→IDLE_B。这只是联调初值，未宣称与外壳一致。按 `face` 记录六个实际摆放方向，只修改 `Config::FACE_MODES`。

## 行为约定

- 姿态：采样约 100 Hz；重力模长 0.8–1.2 g；新面主轴至少 0.78 g、领先次轴 0.20 g。原面保持阈值较低；角速度进入/退出阈值 35/15 deg/s；连续 300 ms 才确认新面。倾斜边界、强运动、无效值和采样中断重置候选，保留最后确认面。启动无有效 IMU 时保持 UNKNOWN。
- 计时：READY 可设置时长；A 依次 Start/Pause/Resume；FINISHED 下 A 确认并回 READY，下次 A 才 Start。B 在所有状态 Reset；同时 A/B 时 B 优先。旋转仅在 TIMER+READY 调整，每格默认 60 秒，可配置。
- 翻出 TIMER、睡眠期间计时继续。结束事件只触发一次；清醒时周期鸣叫。睡眠静音，未确认结束在唤醒后继续提醒。任何面下 A/B 都可以确认已结束计时器。
- POWER 是软件睡眠开关；再次 POWER 或翻到一个新的稳定面解除 POWER 睡眠。物理面本身映射 SLEEP 时仍以该面为准，需翻面唤醒。
- 模式 exit 停音频、清分析状态、清灯效和调试覆盖；enter 设置 mock 背光、天气暂停状态和必要服务。进入 AUDIO 才开始 I2S；进入 SLEEP 停 I2S/FFT、关灯，显示刷新从 500 ms 降到 5 s。IMU、按钮、计时保持工作。
- 音频：16 kHz、512 点（32 ms/帧），32-bit Philips I2S mono；默认左槽、右移 8 位按 24-bit 归一化均为待核对参数。RMS 在去 DC 后、加窗前计算。FFT 16 个对数频段覆盖约 62.5–7500 Hz，频率连续映射红→紫，频段能量决定亮度。低音/高音通过不同位置与色相响应。
- `AUDIO_NOISE_FLOOR` 单位是归一化满量程幅度；`AUDIO_GAIN` 是幅度增益；`AUDIO_SMOOTHING` 为每帧历史权重；`PEAK_DECAY` 是每秒峰值/失流灯效衰减量。静音门限不做自动增益追噪。压缩前选峰值；静音约几帧衰减，断流 200 ms 后主动熄灭。
- Wi-Fi 只由按钮/命令发起；连接超时 12 s 后停止本次尝试，断线不反复重连。驱动只在 setup 初始化，运行期显式断开后轮询，再发起连接，避开 Arduino 核心同步重连等待。不得调用 `waitForConnectResult`。
- NTP 在线连接后请求；从不等待时间有效，也不调用默认会等待的 `getLocalTime`。成功后使用本地系统时钟，断网继续走时；重启掉电后需重新同步，尚无 RTC 保持方案。默认时区 China UTC+8，待确认地点。
- 天气 mock 仅在联网且非睡眠时模拟更新；失败/断网不覆盖缓存。`WeatherData.updatedAt` 支持识别缓存年龄。真实 HTTP 提供者将替换 WeatherService 内部 request/poll 实现，必须用有界异步传输或后台请求；仅写 HTTP timeout 不能让主循环 GET 变为非阻塞。
- 显示边界是 `DisplayModel` 值结构体，真实 LCD 后续只替换 `DisplayManager`。没有 ST7701S 寄存器、RGB timing 或实际背光电路假设。

## 非阻塞边界与故障诊断

应用没有 `delay()`、等联网循环或完整音频帧等待。每圈最多处理一条串口命令、128 个 I2S 样本、一个 FFT 帧；LED 最快 40 Hz。日志通过 4096 字节队列发送，每圈最多写 64 字节，满时丢弃整条并累计 `logDrops`。

硬件访问并非零耗时：Wire 单事务超时 5 ms，初始化单步含有限次事务；Wi-Fi/LEDC SDK 控制调用和 FFT 也有执行成本。灯环使用 NeoPixel 颜色/GRB 缓冲，封装层以相同脉宽交给 Arduino RMT 异步发送，轮询完成，20 ms 未完成则停用并报错，避免 NeoPixel `show()` 的无限等待。发送中的独立缓冲不会被业务改写；发送完成后留 300 µs 复位时间。用 `perf reset`、`status` 的 `maxLoopUs` 在实板验收，特别检查联网/断网和 RMT 异常；本版本是协作式原型，不能宣称硬实时保证。日志拥塞不会影响计时正确性。

若今后测到 SDK 调用长时间阻塞，可仅把该驱动任务隔离；当前不提前增加应用任务系统。IMU 故障保留最后模式并每 2 s 重试，状态明确显示 FAULT；音频硬错误停止采集，可通过 `audio rms/fft` 或重新进入 AUDIO 重启。LED begin 成功仅确认软件资源初始化，无法证明物理灯环接通。

## 依赖依据

- [Espressif LEDC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html)：Arduino-ESP32 3.x 按 pin 调用 LEDC。
- [ESP-IDF Standard I2S](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/peripherals/i2s.html)：标准 I2S/DMA；本工程不混用 legacy I2S。
- [arduinoFFT](https://github.com/kosme/arduinoFFT)：2.0.4 模板接口与 Hann/FFT；该库为 GPL-3.0，发布固件/源码时按依赖许可证处理。
- [Espressif 官方镜像说明](https://docs.espressif.com/projects/arduino-esp32/en/latest/troubleshooting.html)：本次工具链下载使用官方中国镜像，并按原官方索引校验 SHA-256。

完整联调步骤、全部 TODO 与待提供信息见 `docs/BRINGUP.md`。
