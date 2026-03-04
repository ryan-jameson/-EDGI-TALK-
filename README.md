# 🌡️ Edgi-Talk Temperature & Humidity Monitor with MIPI LCD Display

[**中文**](./README_zh.md) | **English**

> A real-time temperature & humidity monitoring system based on the **Infineon PSoC Edge E84 (Cortex-M55)** application core, featuring an **AHT20 sensor** and **MIPI DSI LCD display**, powered by **RT-Thread RTOS**.

---

## ✨ Features

- 🌡️ **Real-time Temperature & Humidity Acquisition** — AHT20 sensor via software I2C (GPIO bit-bang)
- 📺 **512×800 MIPI DSI LCD Display** — RGB565 framebuffer with custom 2D rendering engine
- 🎨 **Self-designed UI System** — Card-style dashboard with large-font data display, no dependency on LVGL
- 🧠 **Multi-threaded Architecture** — Sensor sampling & UI rendering run in independent RT-Thread threads
- 💡 **LED Heartbeat** — Breathing LED indicates system is running
- 🔧 **Bare-metal I2C Driver** — Custom GPIO-level I2C protocol implementation, no external library needed

---

## 🏗️ System Architecture

```
┌──────────────────────────────────────────────────────┐
│                   RT-Thread RTOS (v5.0.2)            │
├──────────────────────────────────────────────────────┤
│                                                      │
│  ┌──────────────┐         ┌───────────────────────┐  │
│  │ Sensor Thread │ ──────▶│  Global Shared Data   │  │
│  │  (AHT20 I2C) │         │  g_aht20_temp/humi    │  │
│  │  Priority: 20 │         └───────────┬───────────┘  │
│  │  Period: 2s   │                     │              │
│  └──────────────┘                     │              │
│                                        ▼              │
│  ┌──────────────────────────────────────────────┐    │
│  │            Main Thread (UI Renderer)          │    │
│  │  ┌────────────┐  ┌─────────────────────────┐ │    │
│  │  │ 2D Engine  │  │   8x16 Font Engine      │ │    │
│  │  │ lcd_fill() │  │   (Scalable 1x/2x/3x)  │ │    │
│  │  └────────────┘  └─────────────────────────┘ │    │
│  │           │                                    │    │
│  │           ▼                                    │    │
│  │  ┌─────────────────────────────┐              │    │
│  │  │  Framebuffer (512×800 RGB565)│──▶ LCD Flush │    │
│  │  │  Cy_GFXSS_Set_FrameBuffer() │              │    │
│  │  └─────────────────────────────┘              │    │
│  └──────────────────────────────────────────────┘    │
│                                                      │
├──────────────────────────────────────────────────────┤
│  HAL Drivers: drv_lcd.c | drv_gpio.c | drv_uart.c   │
├──────────────────────────────────────────────────────┤
│  Hardware: Infineon PSoC Edge E84 — Cortex-M55 Core  │
└──────────────────────────────────────────────────────┘
```

---

## 📂 Project Structure

```
Edgi_Talk_M55_MIPI_LCD/
├── applications/
│   ├── main.c              # Main entry: LCD init, UI framework, data refresh loop
│   └── sensor_task.c       # AHT20 sensor thread: GPIO I2C + data parsing
├── board/
│   ├── board.c             # BSP initialization (cybsp_init)
│   ├── board.h             # Memory layout & heap configuration
│   └── linker_scripts/
│       └── link.ld         # GNU LD linker script for CM55
├── libraries/
│   ├── HAL_Drivers/
│   │   ├── drv_lcd.c       # MIPI DSI LCD driver (512×800, RGB565)
│   │   ├── drv_gpio.c      # GPIO driver
│   │   ├── drv_uart.c      # UART driver (console on UART2)
│   │   ├── drv_soft_i2c.c  # Software I2C driver
│   │   └── ...             # ADC, SPI, PWM, RTC, WDT drivers
│   ├── Common/             # Infineon common board support
│   └── components/         # LVGL, CherryUSB, LittleFS, etc.
├── packages/               # RT-Thread software packages
│   └── pkgs.json           # Package manifest
├── rt-thread/              # RT-Thread kernel source
├── tools/                  # Device Configurator & utilities
├── figures/                # Hardware reference images
├── rtconfig.h              # RT-Thread kernel configuration
├── rtconfig.py             # Build toolchain configuration (ARM GCC)
├── SConstruct              # SCons top-level build script
└── Kconfig                 # Menuconfig entry
```

---

## 🔧 Hardware Requirements

| Component | Specification |
|-----------|---------------|
| **Board** | Infineon PSoC Edge E84 Evaluation Kit (`KIT_PROCE84_EVK`) |
| **MCU** | PSoC Edge E84 — ARM Cortex-M55 (Application Core) |
| **LCD** | 512×800 MIPI DSI TFT LCD Panel (`TL043WVV02`) |
| **Sensor** | AHT20 Temperature & Humidity Sensor (I2C address: `0x38`) |
| **I2C Pins** | SCL → `P9.3`, SDA → `P9.2` (GPIO bit-bang) |
| **LED** | Green LED → `P16.6` |
| **Debug** | Onboard DAP Debugger via USB |

### Hardware Interface Reference

| Interface | Image |
|-----------|-------|
| Backlight | ![Backlight](figures/1.png) |
| MIPI DSI  | ![MIPI](figures/2.png) |
| Power     | ![Power](figures/3.png) |
| BTB Socket| ![BTB1](figures/4.png) ![BTB2](figures/5.png) |
| MCU Pins  | ![MCU1](figures/6.png) ![MCU2](figures/7.png) |

---

## 🚀 Quick Start

### Prerequisites

- **RT-Thread Studio** IDE (or SCons + ARM GCC toolchain)
- **ARM GCC Toolchain** (`arm-none-eabi-gcc`)
- Infineon **Device Configurator** (included in `tools/`)
- USB cable for DAP debugging

### Build & Flash

1. **Clone the repository**
   ```bash
   git clone https://github.com/ryan-jameson/-EDGI-TALK-.git
   cd -EDGI-TALK-
   ```

2. **Open** the project in RT-Thread Studio

3. **Build** the project (SCons-based)
   ```bash
   scons -j8
   ```

4. **Flash firmware** via the onboard DAP debugger

### ⚠️ Boot Sequence (CRITICAL)

The PSoC Edge E84 has a **strict multi-core boot order**. Flash firmware in this exact order:

```
┌──────────────────┐
│   Secure M33     │  ← Flash FIRST
│  (Secure Core)   │
└────────┬─────────┘
         ▼
┌──────────────────┐
│       M33        │  ← Flash SECOND
│ (Non-Secure Core)│
└────────┬─────────┘
         ▼
┌──────────────────┐
│       M55        │  ← Flash LAST (this project)
│(Application Core)│
└──────────────────┘
```

> 💡 If the project doesn't run, first flash the **Edgi_Talk_M33_Blink_LED** project to ensure the M33 secure/non-secure cores are properly initialized.

> To enable the M55 core, configure in the **M33 project**:
> ```
> RT-Thread Settings → Hardware → select SOC Multi Core Mode → Enable CM55 Core
> ```
> ![config](figures/config.png)

---

## 📺 UI Design

The display uses a **card-style dashboard** layout rendered entirely in software (no LVGL dependency):

```
┌──────────────────────────────┐
│                              │
│     Edgi-Talk Monitor        │  ← Title (16×32 font)
│  ─────────────────────────── │  ← Separator line
│                              │
│  ┌────────────────────────┐  │
│  █  Temperature           │  │  ← Orange accent card
│  █                        │  │
│  █     25.6 C             │  │  ← Large font (24×48)
│  █                        │  │
│  └────────────────────────┘  │
│                              │
│  ┌────────────────────────┐  │
│  █  Humidity              │  │  ← Cyan accent card
│  █                        │  │
│  █     62.3 %             │  │  ← Large font (24×48)
│  █                        │  │
│  └────────────────────────┘  │
│                              │
└──────────────────────────────┘
```

### Color Palette

| Element | Color | RGB565 Code |
|---------|-------|-------------|
| Background | Dark Gray | `0x4208` |
| Title / Separator | White | `0xFFFF` |
| Temp Card Accent | Orange | `0xFC08` |
| Humi Card Accent | Cyan | `0x07FF` |
| Data Text (Temp) | Orange | `0xFC08` |
| Data Text (Humi) | Cyan | `0x07FF` |

---

## 🛠️ Technical Details

### Software I2C — AHT20 Driver

The AHT20 sensor is driven by a **custom GPIO bit-bang I2C** implementation in `sensor_task.c`:

- **Address**: `0x38`
- **Init Command**: `0xBE 0x08 0x00`
- **Measurement Trigger**: `0xAC 0x33 0x00`
- **Data Format**: 6 bytes → 20-bit humidity + 20-bit temperature
- **Conversion Formulas**:
  - Temperature: `T = raw × 200 / 1048576 − 50 °C`
  - Humidity: `H = raw × 100 / 1048576 %RH`

### Custom 2D Rendering Engine

The project implements a **zero-dependency 2D graphics engine**:

| Function | Description |
|----------|-------------|
| `lcd_fill()` | Rectangle fill — direct framebuffer pixel write |
| `lcd_flush()` | Push framebuffer to MIPI DSI hardware via `Cy_GFXSS_Set_FrameBuffer()` |
| `lcd_clear()` | Full-screen color fill |
| `lcd_show_char()` | Render a single character with built-in 8×16 font (scalable) |
| `lcd_show_string()` | Render a string with automatic cursor advance |

The built-in font covers **ASCII 32–126** (95 printable characters) in an 8×16 bitmap format, with runtime scaling support (1×, 2×, 3×).

### RT-Thread Configuration Highlights

| Config Item | Value |
|-------------|-------|
| Kernel Version | v5.0.2 |
| Tick Rate | 1000 Hz |
| Console Device | UART2 |
| Main Thread Stack | 2048 bytes |
| Thread Priority Levels | 32 |
| LCD Driver | MIPI DSI (`BSP_USING_LCD`) |
| I2C | HW I2C0 + Soft I2C1 (`P9.3` / `P9.2`) |
| Memory Management | Small Memory + Memheap |

---

## 📦 Software Packages

| Package | Purpose |
|---------|---------|
| FreeRTOS_Wrapper | FreeRTOS API compatibility layer |
| Adafruit-AHTX0 | AHT20 sensor library (Arduino ecosystem) |
| Adafruit-BusIO | I2C/SPI abstraction layer |
| U8g2_Arduino | Monochrome display library |
| Adafruit-Sensor | Unified sensor interface |
| I2C_Tools | I2C bus debugging utilities |

---

## 🔧 Configuration Guide

### Hardware Configuration

To modify pin mapping, clock settings, or MIPI DSI parameters:

```
tools/device-configurator/device-configurator.exe
libs/TARGET_APP_KIT_PSE84_EVAL_EPC2/config/design.modus
```

Save and regenerate code after modifications.

### RT-Thread Kernel / Package Configuration

```bash
# Via RT-Thread Studio GUI or SCons menuconfig
menuconfig
```

---

## ❓ Troubleshooting

| Problem | Solution |
|---------|----------|
| LCD shows nothing | Check MIPI DSI cable, backlight power, and BTB connector |
| Sensor reads fail | Verify AHT20 wiring (SCL→P9.3, SDA→P9.2), check I2C pull-up resistors |
| M55 doesn't boot | Flash firmware in order: M33 Secure → M33 Non-Secure → M55 |
| Console no output | Ensure UART2 USB cable connected, baud rate 115200 |
| Build errors | Verify ARM GCC toolchain path in `rtconfig.py` |

---

## 📄 License

This project is based on **RT-Thread** (Apache-2.0) and **Infineon BSP** (Apache-2.0).

---

## 🙏 Acknowledgments

- [RT-Thread](https://www.rt-thread.org/) — Real-Time Operating System
- [Infineon](https://www.infineon.com/) — PSoC Edge E84 Platform & BSP
- [AOSONG](http://www.aosong.com/) — AHT20 Temperature & Humidity Sensor

---

<p align="center">
  <b>Built with ❤️ on Edgi-Talk Platform</b><br>
  <i>Infineon PSoC Edge E84 × RT-Thread × MIPI LCD × AHT20</i>
</p>
