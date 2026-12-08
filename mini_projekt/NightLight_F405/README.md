# NightLight_F405 — motion-activated night light (STM32CubeIDE project)

**Target MCU:** STM32F405VGT6 laboratory panel with external ST-LINK.

This is a **complete Eclipse/STM32CubeIDE project**, including `.project`, `.cproject`, `.ioc`, startup, linker scripts, CMSIS, ST HAL drivers, CubeMX-generated peripheral initialization files, the OLED library, and the night-light application sources. It is based on the F405 motor laboratory project to preserve known-good peripheral libraries and project settings.

**The OLED is an EXTERNAL 128x64 SSD1306 module**, not an onboard display. The existing TSL2561 light sensor is on the laboratory panel.

## 1. Import and build

1. Download the `feat/nightlight-f405-cubeide` branch, or check out this branch.
2. In STM32CubeIDE: **File → Open Projects from File System → Directory**.
3. Select this exact directory: `mini_projekt/NightLight_F405`, and import the project.
4. Switch build configuration to **Debug** and select **Project → Build Project**.
5. Connect your ST-LINK to the powered F405 board and click **Debug**, then **Resume (F8)**.
6. You do **not** need to create a new project or manually copy the OLED library: these files are already here.

The MCU project is derived from the original `labor_12` F405 motor project, using the same HSE clock and existing I2C1 / TIM3 / TIM10 mappings. Old unused DAC/motor peripheral code is left in the CubeMX donor files for compatibility; it is **not started in main.c**. **Do not attach a motor to PC6** while using this mini project.

**Caution:** To avoid CubeMX overwriting the replacement application `main.c`, do not regenerate code unless you have backed up that file or moved your application logic into USER CODE sections. The shipped peripheral source is already configured for this application.

## 2. External wiring

| Module | Connect to F405 | Notes |
|---|---|---|
| SSD1306 OLED VCC | 3.3V | Four-pin **I2C** module, 128x64 |
| SSD1306 OLED GND | GND | Common ground |
| SSD1306 OLED SCL | PB6 | I2C1 SCL |
| SSD1306 OLED SDA | PB7 | I2C1 SDA |
| PIR OUT | PC2 | Logic HIGH must be compatible with 3.3V MCU |
| PIR GND | GND | Common ground |
| PIR VCC | PIR-rated supply | HC-SR501 commonly uses ~5V; check **your** sensor |
| PWM LED + | PC6 through 330 ohm series resistor | TIM3 CH1 |
| PWM LED - | GND | Shorter LED leg, flat side |

Panel-integrated: TSL2561 light sensor on I2C1 at address 0x39; HMI button PD8; four LEDs on PD7/PD6/PD5/PD4.

**The repository confirms the MCU pin mappings but not the physical header positions of the user's exact F405 panel. Check which board header exposes PB6, PB7, PC2 and PC6 before connecting.** Make sure there is a 3.3V I2C pull-up on SCL/SDA. Do not feed 5V signal levels to the I2C pins. If the PIR is a 5V-logic module, level-shift the signal.

## 3. Operating modes

The PD8 user button cycles:
- **AUTO:** if the light is below a filtered raw-count threshold and the PIR detects motion, PWM brightness increases. After the PIR returns LOW, a 20s hold timer runs and then the LED fades out.
- **MANUAL:** LED at 70% duty, regardless of sensor.
- **OFF:** LED disabled.

The OLED reports mode, light level, PIR level, PWM duty and hold time. The four onboard LEDs indicate AUTO, darkness, PIR and LED-on states.

## 4. Peripherals and exact timer frequencies

F405 panel's existing clock: HSE 8 MHz, PLL SYSCLK 168 MHz, APB1 42 MHz (TIM3 timer clock 84 MHz), APB2 84 MHz (TIM10 clock 168 MHz).

- **TIM3 CH1 PWM** on PC6: PSC=83, ARR=999 → **1,000 Hz**.
- **TIM10 periodic interrupt**: PSC=16799, ARR=999 → **10 Hz** (100 ms).
- **I2C1**: PB6 SCL / PB7 SDA, 100 kHz.
- **PC2 GPIO input**: Pull-down, digital PIR output.
- **PD8 GPIO input**: Pull-down, user pushbutton.
- **PD4…PD7 GPIO output**: Status LEDs.

PC6 is the exposed external PWM LED output (TIM3_CH1). Confirm the PC6 header position and connect it through 330 ohms to LED anode; LED cathode goes to GND. No additional hardware timer wiring is necessary.

## 5. Initial test order

1. With PIR disconnected: flash firmware and press PD8 once. MANUAL mode should light the PWM LED at approximately 70%, then the next press turns it OFF. This tests the STM32, GPIO, TIM3 and LED wiring without sensor prerequisites.
2. Connect external OLED to PB6/PB7, 3.3V/GND; its text display should update.
3. Cover and uncover the board's light sensor; the OLED's raw CH0 light reading should change. Threshold in `Core/Inc/nightlight.h` defaults to **2,000 raw counts**, which may need tuning for ambient conditions.
4. Connect the PIR to the rated supply, PC2 and shared GND. Wait ~60 seconds for software PIR warmup, enter AUTO and cover the light sensor.
5. Move in front of PIR: PWM LED fades in, stays on while PIR is HIGH, then holds for 20 seconds after PIR returns LOW before fading out.
6. If needed, use the debugger to inspect `nl.mode`, `nl.is_dark`, `nl.pir_active`, `nl.target_percent`, `nl.output_percent` and `tick100ms` at a breakpoint in main.c.

## 6. Source structure

- `Core/Src/main.c`: hardware startup, scheduling, debounced button, PWM and status LEDs.
- `Core/Src/nightlight.c`: reusable state machine, timer hold and brightness algorithm.
- `Core/Src/f405_light.c`: TSL2561 I2C driver with status-based error handling.
- `Core/Src/nightlight_ui.c`: display formatting with the existing F405-compatible OLED driver.
- `Core/Src/OLED.c`, `OLED_fonts.c`: prior F405 project driver, unchanged.
- `tests/test_nightlight.c.example`: standalone logic test **not compiled by CubeIDE**; rename to .c if you want to run it with native GCC.

To run the native test in the project directory:

```bash
gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc Core/Src/nightlight.c -x c tests/test_nightlight.c.example -o /tmp/nightlight_test
/tmp/nightlight_test
```

## Stability notes

The OLED driver uses a finite 25ms timeout for I2C transfers rather than HAL_MAX_DELAY, preventing an indefinite lockup if the external OLED or shared bus becomes disconnected. The OLED address is 0x3C (7-bit). Confirm 3.3V I2C pull-ups.

The PWM output was moved from the panel-internal motor pin PA5/TIM2 to the breadboard-accessible PC6/TIM3_CH1. The original motor/encoder/DAC scaffolding remains in the donor project but is unused by this application. When editing CubeMX settings, back up main.c before regenerating.

## Verification status

The pure C night-light control logic passed GCC tests in the preparation environment. A native STM32CubeIDE/ARM GCC and physical STM32F405VGT6 target were **not available** in that environment, so complete firmware build and real hardware operation remain to be verified on your board.
