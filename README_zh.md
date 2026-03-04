# 🌡️ Edgi-Talk 温湿度监测仪 — MIPI LCD 实时显示系统

**中文** | [**English**](./README.md)

> 基于 **英飞凌 PSoC Edge E84 (Cortex-M55)** 应用核的实时温湿度监测系统，搭载 **AHT20 传感器** 与 **MIPI DSI LCD 屏幕**，运行 **RT-Thread 实时操作系统**。

---

## ✨ 功能特性

- 🌡️ **实时温湿度采集** — AHT20 传感器，通过软件 I2C（GPIO 模拟）驱动
- 📺 **512×800 MIPI DSI LCD 显示** — RGB565 帧缓冲，自研 2D 渲染引擎
- 🎨 **自研 UI 系统** — 卡片式仪表盘界面，大字体数据显示，无需依赖 LVGL
- 🧠 **多线程架构** — 传感器采样与 UI 渲染分别运行在独立的 RT-Thread 线程中
- 💡 **LED 心跳指示** — 呼吸灯效果指示系统运行状态
- 🔧 **裸机 I2C 驱动** — 自研 GPIO 级 I2C 协议实现，无需外部库依赖

---

## 🏗️ 系统架构

```
┌──────────────────────────────────────────────────────┐
│                   RT-Thread RTOS (v5.0.2)            │
├──────────────────────────────────────────────────────┤
│                                                      │
│  ┌──────────────┐         ┌───────────────────────┐  │
│  │  传感器线程   │ ──────▶│     全局共享数据       │  │
│  │ (AHT20 I2C)  │         │  g_aht20_temp/humi    │  │
│  │  优先级: 20   │         └───────────┬───────────┘  │
│  │  周期: 2秒    │                     │              │
│  └──────────────┘                     │              │
│                                        ▼              │
│  ┌──────────────────────────────────────────────┐    │
│  │           主线程 (UI 渲染器)                   │    │
│  │  ┌────────────┐  ┌─────────────────────────┐ │    │
│  │  │ 2D 绘图引擎│  │  8x16 字体渲染引擎      │ │    │
│  │  │ lcd_fill() │  │  (支持 1x/2x/3x 缩放)  │ │    │
│  │  └────────────┘  └─────────────────────────┘ │    │
│  │           │                                    │    │
│  │           ▼                                    │    │
│  │  ┌─────────────────────────────┐              │    │
│  │  │ 帧缓冲 (512×800 RGB565)     │──▶ LCD 刷新  │    │
│  │  │ Cy_GFXSS_Set_FrameBuffer() │              │    │
│  │  └─────────────────────────────┘              │    │
│  └──────────────────────────────────────────────┘    │
│                                                      │
├──────────────────────────────────────────────────────┤
│  HAL 驱动: drv_lcd.c | drv_gpio.c | drv_uart.c      │
├──────────────────────────────────────────────────────┤
│  硬件: 英飞凌 PSoC Edge E84 — Cortex-M55 应用核      │
└──────────────────────────────────────────────────────┘
```

---

## 📂 工程目录结构

```
Edgi_Talk_M55_MIPI_LCD/
├── applications/
│   ├── main.c              # 主入口：LCD 初始化、UI 框架绘制、数据刷新循环
│   └── sensor_task.c       # AHT20 传感器线程：GPIO I2C 驱动 + 数据解析
├── board/
│   ├── board.c             # BSP 板级初始化 (cybsp_init)
│   ├── board.h             # 内存布局与堆配置
│   └── linker_scripts/
│       └── link.ld         # CM55 的 GNU LD 链接脚本
├── libraries/
│   ├── HAL_Drivers/
│   │   ├── drv_lcd.c       # MIPI DSI LCD 驱动 (512×800, RGB565)
│   │   ├── drv_gpio.c      # GPIO 驱动
│   │   ├── drv_uart.c      # UART 驱动 (控制台使用 UART2)
│   │   ├── drv_soft_i2c.c  # 软件 I2C 驱动
│   │   └── ...             # ADC、SPI、PWM、RTC、WDT 等驱动
│   ├── Common/             # 英飞凌通用板级支持
│   └── components/         # LVGL、CherryUSB、LittleFS 等组件
├── packages/               # RT-Thread 软件包
│   └── pkgs.json           # 软件包清单
├── rt-thread/              # RT-Thread 内核源码
├── tools/                  # Device Configurator 及工具
├── figures/                # 硬件参考图片
├── rtconfig.h              # RT-Thread 内核配置
├── rtconfig.py             # 构建工具链配置 (ARM GCC)
├── SConstruct              # SCons 顶层构建脚本
└── Kconfig                 # Menuconfig 入口
```

---

## 🔧 硬件需求

| 组件 | 规格 |
|------|------|
| **开发板** | 英飞凌 PSoC Edge E84 评估套件 (`KIT_PROCE84_EVK`) |
| **MCU** | PSoC Edge E84 — ARM Cortex-M55 (应用核) |
| **LCD** | 512×800 MIPI DSI TFT LCD 面板 (`TL043WVV02`) |
| **传感器** | AHT20 温湿度传感器 (I2C 地址: `0x38`) |
| **I2C 引脚** | SCL → `P9.3`, SDA → `P9.2` (GPIO 模拟) |
| **LED** | 绿色 LED → `P16.6` |
| **调试接口** | 板载 DAP 调试器 (USB) |

### 硬件接口参考

| 接口 | 图片 |
|------|------|
| 背光接口 | ![背光](figures/1.png) |
| MIPI 接口 | ![MIPI](figures/2.png) |
| 电源接口 | ![电源](figures/3.png) |
| BTB 座子 | ![BTB1](figures/4.png) ![BTB2](figures/5.png) |
| MCU 接口 | ![MCU1](figures/6.png) ![MCU2](figures/7.png) |

---

## 🚀 快速开始

### 环境准备

- **RT-Thread Studio** IDE（或 SCons + ARM GCC 工具链）
- **ARM GCC 工具链** (`arm-none-eabi-gcc`)
- 英飞凌 **Device Configurator**（已包含在 `tools/` 目录中）
- USB 数据线（用于 DAP 调试）

### 编译与烧录

1. **克隆仓库**
   ```bash
   git clone https://github.com/ryan-jameson/-EDGI-TALK-.git
   cd -EDGI-TALK-
   ```

2. 在 **RT-Thread Studio** 中**打开**工程

3. **编译**工程（基于 SCons 构建）
   ```bash
   scons -j8
   ```

4. 通过板载 **DAP 调试器**烧录固件

### ⚠️ 启动顺序（非常重要）

PSoC Edge E84 有**严格的多核启动顺序**，请按以下顺序烧录固件：

```
┌──────────────────┐
│   Secure M33     │  ← 第一步烧录
│   (安全核)        │
└────────┬─────────┘
         ▼
┌──────────────────┐
│       M33        │  ← 第二步烧录
│   (非安全核)      │
└────────┬─────────┘
         ▼
┌──────────────────┐
│       M55        │  ← 第三步烧录（本工程）
│   (应用处理器)    │
└──────────────────┘
```

> 💡 若工程无法正常运行，请先烧录 **Edgi_Talk_M33_Blink_LED** 工程，确保 M33 安全核 / 非安全核已正确初始化。

> 开启 M55 核心，需要在 **M33 工程**中配置：
> ```
> RT-Thread Settings → 硬件 → select SOC Multi Core Mode → Enable CM55 Core
> ```
> ![config](figures/config.png)

---

## 📺 UI 界面设计

显示界面采用**卡片式仪表盘**布局，完全通过软件渲染（不依赖 LVGL）：

```
┌──────────────────────────────┐
│                              │
│     Edgi-Talk Monitor        │  ← 标题 (16×32 字体)
│  ─────────────────────────── │  ← 分隔线
│                              │
│  ┌────────────────────────┐  │
│  █  Temperature           │  │  ← 橙色点缀卡片
│  █                        │  │
│  █     25.6 C             │  │  ← 超大字体 (24×48)
│  █                        │  │
│  └────────────────────────┘  │
│                              │
│  ┌────────────────────────┐  │
│  █  Humidity              │  │  ← 青色点缀卡片
│  █                        │  │
│  █     62.3 %             │  │  ← 超大字体 (24×48)
│  █                        │  │
│  └────────────────────────┘  │
│                              │
└──────────────────────────────┘
```

### 配色方案

| 元素 | 颜色 | RGB565 编码 |
|------|------|-------------|
| 背景 | 深灰色 | `0x4208` |
| 标题 / 分隔线 | 白色 | `0xFFFF` |
| 温度卡片装饰 | 橙色 | `0xFC08` |
| 湿度卡片装饰 | 青色 | `0x07FF` |
| 温度数值文字 | 橙色 | `0xFC08` |
| 湿度数值文字 | 青色 | `0x07FF` |

---

## 🛠️ 技术细节

### 软件 I2C — AHT20 驱动

AHT20 传感器由 `sensor_task.c` 中的**自研 GPIO 模拟 I2C** 驱动：

- **设备地址**: `0x38`
- **初始化命令**: `0xBE 0x08 0x00`
- **触发测量命令**: `0xAC 0x33 0x00`
- **数据格式**: 6 字节 → 20 位湿度 + 20 位温度
- **转换公式**:
  - 温度: `T = raw × 200 / 1048576 − 50 °C`
  - 湿度: `H = raw × 100 / 1048576 %RH`

### 自研 2D 渲染引擎

工程实现了一个**零依赖的 2D 图形引擎**：

| 函数 | 功能 |
|------|------|
| `lcd_fill()` | 矩形填充 — 直接操作帧缓冲像素 |
| `lcd_flush()` | 将帧缓冲推送到 MIPI DSI 硬件（通过 `Cy_GFXSS_Set_FrameBuffer()`） |
| `lcd_clear()` | 全屏颜色填充 |
| `lcd_show_char()` | 渲染单个字符，使用内置 8×16 点阵字库（可缩放） |
| `lcd_show_string()` | 渲染字符串，自动光标移动 |

内置字库覆盖 **ASCII 32–126** 共 95 个可打印字符，采用 8×16 位图格式，支持运行时 1 倍、2 倍、3 倍缩放。

### RT-Thread 核心配置

| 配置项 | 值 |
|--------|-----|
| 内核版本 | v5.0.2 |
| 时钟节拍 | 1000 Hz |
| 控制台设备 | UART2 |
| 主线程栈大小 | 2048 字节 |
| 线程优先级级数 | 32 |
| LCD 驱动 | MIPI DSI (`BSP_USING_LCD`) |
| I2C | 硬件 I2C0 + 软件 I2C1 (`P9.3` / `P9.2`) |
| 内存管理 | Small Memory + Memheap |

---

## 📦 软件包列表

| 软件包 | 用途 |
|--------|------|
| FreeRTOS_Wrapper | FreeRTOS API 兼容层 |
| Adafruit-AHTX0 | AHT20 传感器库 (Arduino 生态) |
| Adafruit-BusIO | I2C/SPI 抽象层 |
| U8g2_Arduino | 单色显示库 |
| Adafruit-Sensor | 统一传感器接口 |
| I2C_Tools | I2C 总线调试工具 |

---

## 🔧 配置指南

### 硬件配置

修改引脚映射、时钟设置或 MIPI DSI 参数：

```
tools/device-configurator/device-configurator.exe
libs/TARGET_APP_KIT_PSE84_EVAL_EPC2/config/design.modus
```

修改完成后保存并重新生成代码。

### RT-Thread 内核 / 软件包配置

```bash
# 通过 RT-Thread Studio 图形界面或 SCons menuconfig
menuconfig
```

---

## ❓ 常见问题排查

| 问题 | 解决方案 |
|------|----------|
| LCD 无显示 | 检查 MIPI DSI 排线、背光供电、BTB 连接器 |
| 传感器读取失败 | 确认 AHT20 接线 (SCL→P9.3, SDA→P9.2)，检查 I2C 上拉电阻 |
| M55 无法启动 | 按顺序烧录：M33 安全核 → M33 非安全核 → M55 |
| 控制台无输出 | 确认 UART2 USB 线已连接，波特率 115200 |
| 编译错误 | 检查 `rtconfig.py` 中的 ARM GCC 工具链路径 |

---

## 📄 开源协议

本项目基于 **RT-Thread** (Apache-2.0) 和 **Infineon BSP** (Apache-2.0) 构建。

---

## 🙏 致谢

- [RT-Thread](https://www.rt-thread.org/) — 实时操作系统
- [英飞凌](https://www.infineon.com/) — PSoC Edge E84 平台与 BSP
- [奥松电子](http://www.aosong.com/) — AHT20 温湿度传感器

---

<p align="center">
  <b>基于 Edgi-Talk 平台，用 ❤️ 构建</b><br>
  <i>英飞凌 PSoC Edge E84 × RT-Thread × MIPI LCD × AHT20</i>
</p>
