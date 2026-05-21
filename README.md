# CEG 3136 — Computer Architecture II

Bare-metal embedded systems labs on the STM32L5 (ARM Cortex-M33). All code written from scratch in C and ARM Thumb-2 Assembly — no HAL, no RTOS.

## Labs

### Lab 1 — Embedded Alarm System
3-state alarm (Disarmed → Armed → Triggered) with PIR motion sensor, buzzer, LEDs, and push-button. Custom GPIO/SysTick drivers, EXTI interrupt-driven debouncing, non-blocking timing.

### Lab 2 — LED Pong Game
2-player Pong using I2C GPIO expander (8 LEDs for ball, 6 buttons for paddles) and I2C OLED display. 4-state game FSM with configurable speed, serve rotation, and win-by-2 scoring.

### Lab 3 — Scientific Calculator + PWM Buzzer
Multi-function calculator with I2C capacitive touchpad input and OLED output. All math in ARM Thumb-2 assembly (factorial, Fibonacci, GCD, bubble sort, average, 4-function arithmetic). TIM2 PWM buzzer with frequency control.

### Lab 4 — Multi-App Capstone Platform
Cooperative multi-task platform running 5 apps concurrently: Pong, calculator, SPI environmental sensor (BME680), PI-controlled DC motor, and alarm. Custom drivers for I2C, SPI, ADC, PWM, GPIO, SysTick, and EXTI.

## Tech Stack
- **Language:** C (bare-metal), ARM Thumb-2 Assembly
- **MCU:** STM32L552ZE (ARM Cortex-M33)
- **Protocols:** I2C, SPI, UART, PWM, ADC
- **Peripherals:** BME680 sensor, TB6612FNG motor driver, capacitive touchpad, OLED display, rotary encoder
- **Tools:** STM32CubeIDE, GDB, Make

## Structure
```
CEG3136_Lab1/   — Alarm system
CEG3136_Lab2/   — Pong game
CEG3136_Lab3/   — Calculator + buzzer
CEG3136_Lab4/   — Capstone (all modules integrated)
```

Each lab contains `Src/` (source), `Inc/` (headers), and `Startup/` (vector table / boot assembly).
