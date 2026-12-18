# Snake Game on STM32F401CCU6

Classic Snake Game implemented on an **STM32F401CCU6 Black Pill** microcontroller using an **SSD1306 0.96" I2C OLED Display**, **KY-023 Analog Joystick**, and a **KY-012 Passive Buzzer**.

![Demo Snake Game](assets/demo.gif)

*Note: Please wait a moment for the demo GIF to finish loading.*

## Features
- **Smooth OLED Graphics**: Custom minimalist 5x7 font rendering and grid-based gameplay on a 128x64 SSD1306 OLED via I2C.
- **Start Screen & Animation**: Blinking prompt (`PRESS JOYSTICK TO START`) with an animated snake moving across the bottom of the screen.
- **Anti-Drift Joystick Control**: Uses 4-sample ADC averaging and calibrated deadzone thresholds (`y < 780` for UP, `y > 3100` for DOWN, `x < 900` for LEFT, `x > 3200` for RIGHT) for responsive movement without drift.
- **Sound Effects**: Multi-tone `Game Over` melody and eating beep feedback generated via **TIM1 PWM** on a passive buzzer.
- **Live Score & Best Score**: Displays current `SCORE` on the top-left and highest `HI:` score on the top-right during gameplay *(stored in RAM; resets on power cycle)*.

## Hardware Requirements
- STM32F401CCU6 (Black Pill)
- SSD1306 0.96-inch I2C OLED Display (128x64)
- KY-023 Dual-Axis Analog Joystick Module
- KY-012 Passive Buzzer Module
- 220Ω Resistor & 100nF Ceramic Capacitor *(not used during breadboard testing)*
- ST-Link V2 Programmer & Breadboard with jumper wires

## Software Requirements
- **STM32CubeMX** (for peripheral & pinout configuration)
- **STM32CubeIDE** (for coding, building, and flashing firmware)

## Schematic & Breadboard Setup

### Circuit Schematic
![Circuit Schematic](assets/schematic.jpg)

### Breadboard Prototype
![Breadboard Setup](assets/breadboard.jpg)

## Connections
> **Note:** The wiring connections listed below are currently based on the **breadboard prototype testing** setup. The **220Ω resistor** and **100nF ceramic capacitor** shown in the schematic were **not used** during this breadboard test.

### OLED Display (SSD1306)
* VCC to 3.3V
* GND to GND
* SCL to PB6
* SDA to PB7

### Analog Joystick (KY-023)
* +5V to 3.3V
* GND to GND
* VRx to PA0
* VRy to PA1
* SW to PA2

### Passive Buzzer (KY-012)
* VCC to 3.3V
* I/O to PA8
* GND to GND