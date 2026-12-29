# 基于 STM32 的智能双模式温控系统

[下载完整工程（ZIP）](https://github.com/IncomparableX/stm32-autotemp/archive/refs/heads/main.zip) · [硬件接线说明](docs/hardware.md) · [实训与故障排查](docs/lab.md) · [预编译固件](firmware/)

本项目基于野火小智 STM32F103C8T6 双 USB 核心板及配套扩展板，面向嵌入式系统课程实训。系统通过 DHT11 采集环境温度，使用 OLED 显示温度及运行状态，并通过 TB6612FNG 驱动直流风扇。自动模式根据温差分级调速，手动模式通过按键选择档位。

## 系统功能

- **温度采集与显示**　采样周期为 2.2 s。开机显示“数智技术学院”欢迎界面，随后显示温度、控制模式、设定阈值或手动档位及目标占空比。
- **自动控制**　上电默认进入自动模式，温度阈值为 20 ℃。阈值可在 10～45 ℃ 范围内调节，复位后恢复默认值。
- **手动控制**　每次切换至手动模式时，风扇进入 0 档，蓝色指示灯点亮，蜂鸣器停止报警。
- **风扇驱动**　TIM3 通道 3 输出 20 kHz PWM 信号。启动和升档采用渐增占空比的方式，停机指令立即生效。

### 自动调速与报警

温差 ΔT 为实测温度减去设定阈值。下表适用于自动模式下有有效温度数据的情况。

| 温差 ΔT | 目标 PWM 占空比 | 风扇状态 | 指示灯 |
| --- | ---: | --- | --- |
| ΔT ≤ 0 ℃ | 0% | 停机 | 绿色 |
| 0 ℃ < ΔT ≤ 2 ℃ | 45% | 低速 | 红色 |
| 2 ℃ < ΔT ≤ 5 ℃ | 70% | 中速 | 红色 |
| ΔT > 5 ℃ | 100% | 高速 | 红色 |

进入超温状态时，蜂鸣器连续短响三次。持续超温期间，每 2 s 短响一次。调速档位变化不会重复触发首次报警。温度降至阈值或以下时，风扇停机，报警解除。

OLED 底部百分比表示目标占空比，分段条表示当前 PWM 输出。系统未配置转速传感器，实际转速需另行测量。

### 按键定义

| 按键 | 引脚 | 自动模式 | 手动模式 |
| --- | --- | --- | --- |
| 扩展板 KEY | PB15 | 切换至手动模式 | 切换至自动模式 |
| 核心板 KEY1 | PA0 | 阈值增加 1 ℃ | 升一档 |
| 核心板 KEY2 | PC13 | 阈值降低 1 ℃ | 降一档 |

阈值和档位均可循环调节。手动模式 0～3 档的目标占空比分别为 0%、45%、70%、100%。按键按下后仅触发一次，长按不连续触发。

## 硬件连接

| 模块 | 扩展板接口或模块端子 | 信号与引脚 |
| --- | --- | --- |
| SSD1306 OLED，128 × 64 | U5，OLED 专用接口 | SCL → PB6，SDA → PB7 |
| DHT11 温湿度传感器 | J20，通用 IO3 | I/O → PB12 |
| 有源蜂鸣器 | J14，通用 IO4 | SIG → PA6 |
| TB6612FNG 电机驱动模块 | A 通道 | PWMA → PB0，AIN1 → PA4，AIN2 → PA5，STBY → PA7 |
| SWD 下载器 | 核心板 SWD 接口 | SWDIO → PA13，SWCLK → PA14，GND 共地 |

> [!WARNING]
> 接线前应断开电源。室温高于 20 ℃ 时，系统首次取得有效读数后可能自动启动风扇。首次烧录时应断开电机，试转前应固定电机并拆下扇叶。电机驱动模块的逻辑电源与电机电源接法见[硬件接线说明](docs/hardware.md)。

## 工程下载与固件烧录

1. 下载并解压[完整工程](https://github.com/IncomparableX/stm32-autotemp/archive/refs/heads/main.zip)。使用预编译固件时，无需安装编译工具链。
2. 连接显示屏、温度传感器、蜂鸣器及 SWD 下载器，确认 BOOT0 为低电平。
3. 使用与下载器兼容的烧录工具，按下表选择一种固件格式。烧录完成后复位开发板。
4. 核对欢迎界面、温度读数和默认阈值。确认采样正常后，断电连接电机驱动模块与电机，按[实训指导](docs/lab.md)完成验收。

| 文件 | 烧录说明 |
| --- | --- |
| [autotemp.hex](firmware/autotemp.hex) | Intel HEX 格式，文件包含写入地址 |
| [autotemp.bin](firmware/autotemp.bin) | 原始二进制格式，起始地址为 `0x08000000` |

校验值见 [SHA256SUMS](firmware/SHA256SUMS)。单独下载固件时，应在 GitHub 文件页面选择 **Download raw file**，避免将网页保存为固件。

## 源码构建

工程采用 C11、STM32 HAL、CMake 和 Ninja，已包含 CMSIS、HAL 驱动、启动文件和链接脚本。首次构建无需重新生成 CubeMX 工程。

**VS Code**　配置 STM32Cube 开发环境及 CMake Tools，打开包含 `CMakeLists.txt` 的工程根目录，选择 `Debug` 预设并执行生成操作。仓库中的 VS Code 配置使用 `cube-cmake`。

**命令行**　安装 CMake 3.22 或更高版本、Ninja 和 Arm GNU Toolchain，确保 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy` 位于 PATH 中，工具链包含 newlib-nano。在工程根目录执行以下命令。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

构建产物位于 `build/Debug/`，包括 `autotemp.elf`、`autotemp.hex` 和 `autotemp.bin`。修改源码后应使用该目录中的新固件。构建过程不会覆盖 `firmware/` 中的发布版本。

## 离线测试

在安装 Python 3.8 或更高版本及本机 GCC 的计算机上，进入工程根目录执行以下命令。

```sh
python Tests/run.py
```

测试范围包括温控逻辑、OLED 界面绘制及 DHT11 模拟波形解析。电源稳定性、实际通信时序和电机起转情况需在实物上验证。

## 工程结构

| 目录或文件 | 主要内容 |
| --- | --- |
| [App/](App/) | 温控算法、按键处理、传感器驱动、显示与报警 |
| [Core/](Core/) | 主程序、系统时钟、GPIO 和定时器初始化 |
| [Drivers/](Drivers/) | CMSIS 和 STM32F1 HAL 驱动 |
| [cmake/](cmake/) | 交叉编译工具链及构建配置 |
| [Tests/](Tests/) | 主机端测试程序及执行脚本 |
| [docs/](docs/) | 硬件接线说明与实训指导 |
| [firmware/](firmware/) | 预编译固件及 SHA-256 校验值 |
| [autotemp.ioc](autotemp.ioc) | STM32CubeMX 工程配置 |

## 使用范围与第三方组件

本工程用于教学与实验。连续三次采样失败时，自动模式停止风扇并解除报警，手动模式保留当前档位。该故障处理策略不适用于设备过热保护。

第三方组件保留原有版权声明及许可文件，详见 [CMSIS](Drivers/CMSIS/LICENSE.txt)、[STM32F1 器件支持文件](Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) 和 [STM32F1 HAL](Drivers/STM32F1xx_HAL_Driver/LICENSE.txt)。
