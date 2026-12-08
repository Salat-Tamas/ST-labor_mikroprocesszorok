# NightLight_F405 — repaired STM32CubeIDE project

## Why the project stopped working

The original application was overwritten when CubeMX regenerated `Core/Src/main.c` after the PWM output was moved from PA5/TIM2 to PC6/TIM3. The regenerated source entered an empty `while(1)` loop, so the OLED, PIR logic, button and PWM never ran.

**Fix:** The complete application has been restored inside CubeMX `/* USER CODE BEGIN ... */` sections. PWM uses **TIM3 CH1 on PC6**. Stale TIM2 declarations and TIM2 `.ioc` settings have been removed. The external OLED driver's I2C transfers now have finite timeouts rather than `HAL_MAX_DELAY`, and the application periodically retries a disconnected OLED.

**This fix has been inspected statically and the standalone C state-machine test passes. A full STM32CubeIDE build and physical-board test are still required.**

## Hardware

**Target:** STM32F405VGT6 laboratory board, external ST-LINK.

This board's lab project uses an **onboard TSL2561 light sensor** on I2C1. **The SSD1306 OLED is a separate, externally connected module.**

| Item | Signal | Notes |
|---|---|---|
| External OLED SCL | PB6 (I2C1_SCL) | shared with onboard light sensor |
| External OLED SDA | PB7 (I2C1_SDA) | shared with onboard light sensor |
| External OLED VCC | 3.3V | verify the module is 3.3V-compatible |
| External OLED GND | GND | common ground |
| PIR OUT | PC1 | must be 3.3V-compatible output |
| PIR GND | GND | common ground |
| PIR VCC | PIR-rated supply | HC-SR501 commonly takes 5V; check specific module |
| PWM LED anode (+) | **PC6 via 330 ohm resistor** | TIM3 CH1 |
| PWM LED cathode (-) | GND | no external MOSFET required for a small indicator LED |
| Mode button | PD8 | onboard, active HIGH, pull-down |
| Onboard status LEDs | PD7, PD6, PD5, PD4 | AUTO, darkness, PIR, light output |

Ensure that the named GPIO pins are actually exposed on your particular panel; a GPIO existing on the chip does not guarantee a front-panel header.

If using an HC-SR501 module powered from 5V, verify that its OUT pin delivers a safe 3.3V logic HIGH; otherwise add a level shifter. Power off before rewiring.

## Import, build, and flash

1. Checkout the **fix/nightlight-f405-runtime** branch of `Salat-Tamas/ST-labor_mikroprocesszorok`.
2. STM32CubeIDE → **File → Open Projects from File System**, select `mini_projekt/NightLight_F405`.
3. **Project → Clean**, then **Project → Build Project** (Debug configuration).
4. With external wiring checked, power the F405 lab board and connect ST-LINK.
5. Press **Debug**, then **Resume (F8)** if execution pauses at `main()`.

**Do not copy the older application `main.c` from the feature branch or a previous ZIP.** It uses TIM2/PA5 and will reintroduce the old pin mapping.

### Peripherals

- `I2C1` PB6 (SCL), PB7 (SDA), 100 kHz.
- `TIM3` CH1 on **PC6**, PWM mode 1, prescaler 83, ARR 999. Under the existing F405 168 MHz clock, APB1 timer clock is 84 MHz → **1 kHz PWM**.
- `TIM10` prescaler 16799, ARR 999, 168 MHz timer clock → **10 Hz interrupt** (one tick every 100ms).
- `PC1` PIR input with internal pull-down.
- `PD8` pushbutton input with internal pull-down.
- `PD4...PD7` indicator LED outputs.

The original motor-lab DAC configuration on PA4 remains generated but is not used by the application; do not connect or drive a motor.

## Test sequence

1. **USB/ST-LINK only:** If the board is not detected by ST-LINK, disconnect all external wiring and investigate power/ST-LINK/hardware before debugging software.
2. **PWM + button:** Connect the PC6 LED via 330 ohm series resistor. Run firmware, press PD8 once to enter MANUAL. `nl.output_percent` should rise to 70 and `htim3.Instance->CCR1` should reach 700. Press again for OFF.
3. **OLED:** Connect external 128x64 SSD1306 to PB6/PB7, 3.3V/GND. Reset or allow up to 3s for OLED reconnection. It should show the system dashboard.
4. **Light:** Cover the onboard TSL2561. The raw `Light:` reading should decrease. The default darkness threshold is 2000 raw CH0 counts; adjust `NL_LIGHT_THRESHOLD` in `Core/Inc/nightlight.h` for your lighting.
5. **PIR:** With PC1 wired to a compatible PIR digital output and correct supply/GND, wait 60s from MCU boot. In AUTO and darkness, motion turns on the lamp; after PIR output becomes LOW the lamp stays on 20s then fades out.
6. If the screen is blank but PC6 LED/manual mode works, inspect I2C wiring and OLED address (assumed 0x3C). The application should continue running without an OLED.

### CubeIDE debugger expressions
```c
nl.mode
nl.sensor_ok
nl.is_dark
nl.pir_active
nl.target_percent
nl.output_percent
tick100ms
htim3.Instance->CCR1
```
`tick100ms` increments at 10 Hz; `htim3.Instance->CCR1` reads 0..1000 (700 in manual mode). These are best inspected while paused at a breakpoint inside `main()`.

### Standalone C logic test

Run from the imported project folder using desktop GCC:
```bash
gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc Core/Src/nightlight.c -x c tests/test_nightlight.c.example -o nightlight_test
./nightlight_test
```

The test confirms AUTO/MANUAL/OFF operation, PIR warm-up, fade increments, sensor fail-safe behavior and motion-hold timing. This does not substitute for ARM firmware compilation or a hardware test.

## Source files

- `Core/Src/main.c`: startup, debounce, periodic scheduling, TIM3 PWM and OLED retry, inside CubeMX-protected USER CODE blocks.
- `Core/Src/nightlight.c`: state machine.
- `Core/Src/f405_light.c`: onboard TSL2561 I2C driver.
- `Core/Src/nightlight_ui.c`: OLED dashboard.
- `Core/Src/OLED.c`, `OLED_fonts.c`: F405-compatible OLED driver.
- `NightLight_F405.ioc`: STM32CubeMX configuration.

When regenerating code in the future, review CubeMX's pending file changes and retain your application code. It is now placed inside USER CODE blocks, but any manually customized driver or peripheral file outside protected regions may still require care.
