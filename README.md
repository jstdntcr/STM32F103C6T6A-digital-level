# Digital level on STM32F103C6T6A

A digital level with a 0.96-inch OLED display and an MPU-6050 / MPU-6500 sensor. The firmware accesses STM32 registers through CMSIS. It measures tilt along two axes and displays the angles in degrees. When the tilt on both axes is at most 1°, the display shows `LEVEL`.

## Demonstration

![Tilting the assembled digital level as the OLED readings change](docs/tilt-demo.gif)

The simulated breadboard assembly tilts around the X and Y axes. The display and its close-up show the angles computed by the same firmware in sync.

## Components

- STM32F103C6T6A (Blue Pill), 32 KB Flash, 10 KB RAM.
- SSD1306 OLED, 128 × 64, I²C, address `0x3C`.
- MPU-6050 / MPU-6500, I²C, address `0x68`. The code identifies the chip using the `WHO_AM_I` register.
- 30-row breadboard, Dupont jumper wires and an ST-LINK programmer.

## Wiring

![Wiring diagram for the STM32, OLED and MPU](docs/wiring.svg)

Place the STM32 across the center gap in columns `d` and `h`, rows 1–20, with the USB connector facing the first row. Place the MPU in column `j`, rows 23–30, with VCC at row 23. Power comes from the STM32 3.3 V output. The breadboard power rails are unused.

## Flashing the firmware

1. Open the project in STM32CubeIDE.
2. Connect ST-LINK via SWD (SWDIO, SWCLK, GND and board power according to the programmer in use).
3. Build the project and start debugging (F11), then resume execution (F8).
4. Verify that `i2c_scan_result.found_count == 2`, `level_result.state == LEVEL_RUNNING` and `level_result.sample_count` is increasing.

The `level_result` structure also exposes raw accelerometer readings and the `angle_x` and `angle_y` values. To check tilt measurements, slowly tilt the sensor while the board is powered. The angles are calculated from the acceleration vector, so readings are most accurate when the sensor is stationary.

## Code structure

| File | Purpose |
| --- | --- |
| `Core/Src/main.c` | 8 MHz system clock, SysTick and main loop |
| `Core/Src/i2c1.c` | GPIO and I²C initialization, bus recovery, register reads and writes |
| `Core/Src/i2c_scanner.c` | I²C bus device discovery |
| `Core/Src/mpu6050.c` | MPU-6050 / MPU-6500 configuration and accelerometer reads |
| `Core/Src/oled.c` | SSD1306 initialization, font and framebuffer |
| `Core/Src/digital_level.c` | Angle calculation and display output |

I²C operates at 80 kHz to account for the repeated START limitation documented for the STM32F103 (ES0348, section 2.8.5). HAL support is disabled in the STM32CubeIDE build settings. The `.ioc` file contains the original pin configuration. Regenerating code in CubeMX may overwrite the manual register initialization.
