# NXP_Car v2 — firmware backbone

New, clean-slate firmware structure for the redesigned NXP Cup car
(`KnightRider::Kitty` v2). The old MKV58F1M0VLQ24 firmware in `targets/MKV/`
is kept untouched as reference.

## New hardware

| Item | New design |
|---|---|
| MCU | **MIMXRT1062DVJ6B** — Cortex-M7 @ 600 MHz, 1 MB RAM, no internal flash, external W25Q64 (8 MB) |
| Drive | **One brushed motor** for both rear wheels, **no encoder** |
| Steering | Servo |
| Cameras | **Two line-scan cameras** (same model as before), orientation TBD — assumed one horizontal, one vertical |
| Display | **OLED over I2C** (LPI2C1: SCL `GPIO_AD_B1_00`, SDA `GPIO_AD_B1_01`) — replaces the 7-segment display |
| Ultrasonic | HC-SR04 class sensor (optional, kept as an interface) |
| Board | Completely new custom PCB |

## Architecture

```ini
main.cpp
  └── Car (app/Car)                 orchestrator: menu, camera polling, control, telemetry
        ├── Menu          (app)     OLED text menu over Params, 4 buttons
        ├── Telemetry     (app)     56-byte binary frame + ASCII tuning commands
        ├── CameraFusion  (algorithms)  two cameras -> one track position / pattern event
        │     ├── LineTracker     128-px line -> filtered position (port of old camera.cpp)
        │     └── PatternDetector Pearson correlation + crossings
        ├── DriveController (algorithms)  throttle + steering, corner slowdown, ramp
        │     └── ObstacleStopper  two-stage pattern/obstacle stop
        └── Board (platform/rt1062)  owns all peripherals, exposes HAL interfaces
              ├── SystemClock, Uart, Gpio, Pwm, LineScanCamera x2, Ultrasonic
              ├── BrushedMotor (H-bridge), Servo (PWM)
              └── OledI2c (SSD1306-class text grid over LPI2C1)
```

All hardware access goes through `include/kitty/hal/I*.hpp`. RT1062 drivers live in
`include/kitty/platform/rt1062/` and are currently **stubs** with `TODO(hw)` comments.
No vendor / SDK / CMSIS code is included.

## Directory layout

```ini
nxp_car_v2/
├── CMakeLists.txt
├── cmake/arm-none-eabi.cmake
├── include/kitty/
│   ├── Types.hpp, Params.hpp
│   ├── hal/              IClock, IGpio, IPwm, IMotor, IServo, IDisplay,
│   │                     ILineCamera, IUltrasonic, IUart
│   ├── algorithms/       Pid, LineTracker, PatternDetector, CameraFusion,
│   │                     ObstacleStopper, DriveController
│   ├── app/              Menu, Telemetry, Car
│   └── platform/rt1062/  Pins, Board, SystemClock, Gpio, Pwm, Uart, Motor,
│                         Servo, OledI2c, LineScanCamera, Ultrasonic
└── src/                  matching implementations
```

## Building

Host smoke build (stub platform, no SDK, no cross toolchain needed):

```sh
cmake -S nxp_car_v2 -B build-host
cmake --build build-host
```

RT1062 cross build (skeleton; SDK integration pending):

```sh
cmake -S nxp_car_v2 -B build-rt1062 ^
      -DCMAKE_TOOLCHAIN_FILE=nxp_car_v2/cmake/arm-none-eabi.cmake ^
      -DKITTY_TARGET=rt1062
cmake --build build-rt1062
```

## What is implemented vs. stubbed

Implemented (portable, host-buildable):
- `Pid`, `LineTracker` (old line algorithm without encoders), `PatternDetector`
  (Pearson + crossings, time-based blackout, edge-triggered event), `CameraFusion`,
  `DriveController`, `ObstacleStopper`
- `Params` (all tunables, defaults, reset), `Menu` logic + rendering,
  `Telemetry` frame layout + command decoding, `Car` main loop
- `OledI2c` text grid, `BrushedMotor`/`Servo` duty logic, stub Gpio/Pwm/Uart/Camera helpers
  with host-simulation hooks (`injectFrame`, `injectDistance`, `simulateRx`, `simulateInput`)

Stubs / to do on real hardware:
- `Pins.hpp` — only OLED LPI2C1 pins are confirmed; every other pin is `TBD_*`
- `LineScanCamera` — RT1062 timer + 12-bit ADC state machine (port old `NXP_Camera`)
- `OledI2c::show()` — I2C panel init + 6x8 font framebuffer flush over LPI2C1
- `BrushedMotor` — confirm H-bridge truth table (IN1/IN2 PWM vs DIR/EN) and PWM frequency
- `Servo` — confirm pulse range/frequency for the new servo
- `Ultrasonic` — TRIG/ECHO timer + interrupt driver
- `SystemClock` — SysTick 1 ms interrupt; `Uart` — LPUART init + RX interrupt/DMA
- `Pwm`/`Gpio` — FlexPWM / IOMUXC register-level drivers
- `PatternDetector` — re-record templates for the new horizontal and vertical mounts
- MCUXpresso SDK: startup, vector table, linker script for external W25Q64 flash
- `Params::cameraAxis` — confirm which physical camera (A/B) is horizontal once mounted
- Telemetry frame layout — update the external `wykres.py`-style viewer to the 56-byte v2 frame
