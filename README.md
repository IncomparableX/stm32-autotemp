# STM32 智能双模式温控风扇

[下载完整工程 ZIP](https://github.com/IncomparableX/stm32-autotemp/archive/refs/heads/main.zip) · [扩展板接线表](docs/hardware.md) · [课堂实验与故障排查](docs/lab.md) · [预编译固件](firmware/)

用野火小智 STM32F103C8T6 双 USB 核心板和配套扩展板做一台温控风扇。DHT11 每 2.2 秒采样一次，中文 OLED 显示温度、模式和输出。自动模式按温差调速并在超温时声光报警，手动模式用按键切换四个档位。

**课堂小实验**　如果屏幕显示 24.0 ℃，保持环境温度不变，只调整阈值，就能观察全部四种输出。先把阈值调到 24 ℃，再每次按一下 KEY2 逐步调低，最后用 KEY1 调回 24 ℃。

| 阈值示例 | 实测温度减阈值 | 目标 PWM | 状态灯 | 蜂鸣器 |
| --- | --- | --- | --- | --- |
| 24 ℃ | 温差 ≤ 0 ℃ | 0% | 绿 | 静音 |
| 23 ℃ | 0 ℃ < 温差 ≤ 2 ℃ | 45% | 红 | 刚超温时短响三声 |
| 21 ℃ | 2 ℃ < 温差 ≤ 5 ℃ | 70% | 红 | 持续超温时每 2 秒提醒一次 |
| 18 ℃ | 温差 > 5 ℃ | 100% | 红 | 继续提醒 |

无论从哪一档进入超温状态，首次都会响三声。超温期间换档不会重新响三声。屏幕百分比是目标占空比，进度条跟随实际 PWM 输出。系统没有转速传感器，判断电机是否转动还要观察实物。

## 第一次上电

> **先断电接线，先不接马达。** 上电默认自动模式，阈值为 20 ℃。如果室温高于 20 ℃，首次有效采样后就会启动风扇。接入电机前请固定马达，首次试转先取下扇叶。

1. 对照[接线表](docs/hardware.md)接好 DHT11、OLED 和蜂鸣器。核对模块丝印和电源极性。
2. 解压工程，保持 BOOT0 为低，通过支持所用下载器的烧录工具连接 SWD。优先选择 [autotemp.hex](firmware/autotemp.hex)，文件已包含地址。使用 [autotemp.bin](firmware/autotemp.bin) 时指定起始地址 `0x08000000`。两者任选一种。
3. 复位后应看到“数智技术学院”欢迎页，约 2.2 秒后核对温度与默认阈值。黑屏或出现 E1～E4 时，先看[排查步骤](docs/lab.md)。
4. 断电接入 TB6612FNG 和配套 130 马达。优先用分线接法，逻辑电源 VCC 接 3.3 V，电机电源 VM 接 5 V，电源共地。若使用 U6 直插座，先阅读[电压与跳线说明](docs/hardware.md)，J17 选择 **5 V**，禁止给配套马达接 12 V。
5. 上电后按扩展板 KEY 切换到手动，确认蓝灯亮，按 KEY1 逐档试转。再次按 KEY 回到自动模式，按上表完成实验。

| 外设 | 扩展板位置或模块端子 | STM32 引脚 |
| --- | --- | --- |
| 0.96 英寸 SSD1306 OLED，128×64 | **U5 专口**，VCC 接 3.3 V，GND 接地 | SCL → PB6，SDA → PB7 |
| DHT11 | J20，通用 IO3 | I/O → PB12 |
| 野火有源蜂鸣器 | J14，通用 IO4 | SIG → PA6 |
| TB6612FNG A 路 | PWMA、AIN1、AIN2、STBY | PB0、PA4、PA5、PA7 |
| SWD 下载器 | SWDIO、SWCLK、GND | PA13、PA14、GND |

## 按键与异常状态

| 按键 | 自动模式 | 手动模式 |
| --- | --- | --- |
| 扩展板 KEY · PB15 | 切换到手动 0 档，蓝灯亮 | 切换到自动，按最近的有效温度判断 |
| 核心板 KEY1 · PA0 | 阈值增加 1 ℃ | 增加一档 |
| 核心板 KEY2 · PC13 | 阈值减少 1 ℃ | 减少一档 |

阈值在 10～45 ℃ 之间循环，复位后恢复 20 ℃。手动档位按 0%、45%、70%、100% 循环，手动模式不报警。按键每次按下只触发一次。

已有有效读数时，连续漏读一两次会保留上次温度，并显示小号错误码。连续失败三次后显示“读取失败”，自动模式停止风扇、熄灭状态灯并停止报警，手动模式仍可调速。采样成功后自动恢复。**本工程用于教学演示，请勿用于设备过热保护。**

## 从源码编译

工程使用 C11、STM32 HAL 和 CMake。源码已包含所需 CMSIS、HAL、启动文件和链接脚本，可直接构建，无需先用 CubeMX 重新生成。

- **VS Code**　配置 STM32Cube 开发环境和 CMake Tools，打开包含 `CMakeLists.txt` 的工程根目录，选择 `Debug` 预设并生成。仓库里的 VS Code 设置使用 `cube-cmake`。
- **命令行**　准备 CMake 3.22 或更高版本、Ninja、Arm GNU Toolchain（含 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy` 和 newlib-nano），确保工具在 PATH 中。在工程根目录执行以下命令。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

构建结果在 `build/Debug/` 下，包括 `autotemp.elf`、`autotemp.hex`、`autotemp.bin`。修改源码后请烧录新生成的文件。`firmware/` 中保存的是随仓库发布的示例固件，构建不会自动替换它们。校验值见 [SHA256SUMS](firmware/SHA256SUMS)。

## 不接开发板也能做的实验

安装 Python 3.8+ 和电脑本机的 GCC，进入工程根目录运行以下命令。Linux 或 macOS 可用 `python3`。

```sh
python Tests/run.py
```

脚本在临时目录编译并运行三组测试，分别检查控制逻辑、OLED 绘制和模拟 DHT11 波形。实际接线、电源稳定性与风扇起转需要在开发板上验证。

| 想做的修改 | 从这里开始 |
| --- | --- |
| 改默认阈值、按键消抖或报警间隔 | [App/control.h](App/control.h) |
| 改分档边界、占空比和报警逻辑 | [App/control.c](App/control.c) |
| 查看按键、采样与电机如何协同工作 | [App/app.c](App/app.c) |
| 分析传感器时序和校验 | [App/dht11.c](App/dht11.c) |
| 修改欢迎页、温度显示与字模 | [App/oled_ui.c](App/oled_ui.c) · [App/oled_zh.h](App/oled_zh.h) |
| 查看 20 kHz PWM 与引脚配置 | [Core/Src/tim.c](Core/Src/tim.c) · [autotemp.ioc](autotemp.ioc) |

## 第三方组件

随工程保留原始版权声明与许可文件，包括 [CMSIS](Drivers/CMSIS/LICENSE.txt)、[STM32F1 器件支持文件](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) 和 [STM32F1 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)。
