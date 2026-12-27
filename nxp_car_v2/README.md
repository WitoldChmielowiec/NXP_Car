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
              ├── SystemClock, Uart, Gpio, Pwm, Lpi2c, LineScanCamera x2, Ultrasonic
              ├── BrushedMotor (H-bridge), Servo (PWM)
              └── OledI2c (SSD1306-class text grid over LPI2C1)
```

All hardware access goes through `include/kitty/hal/I*.hpp`. RT1062 drivers live
in `include/kitty/platform/rt1062/` and `src/platform/rt1062/`. No vendor / SDK /
CMSIS code is included.

## Directory layout

```ini
nxp_car_v2/
├── CMakeLists.txt
├── cmake/arm-none-eabi.cmake
├── docs/DRIVERS.md        RT1062 driver generation + MCUXpresso SDK integration guide
├── include/kitty/
│   ├── Types.hpp, Params.hpp
│   ├── hal/               IBoard, IClock, IGpio, IPwm, II2c, IMotor, IServo, IDisplay,
│   │                      ILineCamera, IUltrasonic, IUart
│   ├── algorithms/        Pid, LineTracker, PatternDetector, CameraFusion,
│   │                      ObstacleStopper, DriveController
│   ├── app/               Menu, Telemetry, Car
│   └── platform/
│       ├── rt1062/        Pins, Board, SystemClock, Gpio, Pwm, Uart, Lpi2c, Motor,
│       │                  Servo, OledI2c, LineScanCamera, Ultrasonic
│       └── sim/           SimBoard (host fake board + clock/UART/GPIO/I2C/camera/motor/...)
├── src/                   matching implementations (+ platform/sim/SimBoard.cpp)
├── sim/sim_main.cpp       host simulation demo (nxp_car_sim)
└── tests/                 host unit/integration tests (kitty_tests)
```

## Building and testing (host)

Host build uses the stub platform + host simulator; no SDK or cross toolchain
needed (tested with MinGW g++ 15.2, CMake 4.4):

```sh
cmake -S nxp_car_v2 -B build-host -G "MinGW Makefiles"
cmake --build build-host
```

Run the demo and the test-suite:

```sh
./build-host/nxp_car_sim.exe     # 6 s simulated track, telemetry + stop at obstacle
./build-host/kitty_tests.exe     # 27 test cases
cd build-host && ctest --output-on-failure
```

`kitty_tests` covers: telemetry layout/commands, menu rendering + debounce +
run request, full `Car` race cycle (start → drive → pattern → ultrasonic stop →
reset), motor truth table, servo pulse mapping, OLED init/text/grid/page flush,
`SystemClock`, `SimBoard` wiring, PID, `LineTracker`, `PatternDetector`,
`CameraFusion`, `ObstacleStopper`, `DriveController`.

## Building for RT1062

Cross-compile the portable code + platform layer objects with the ARM toolchain
(verified with `arm-none-eabi-gcc 14.3.1`):

```sh
cmake -S nxp_car_v2 -B build-rt1062 \
      -DCMAKE_TOOLCHAIN_FILE=nxp_car_v2/cmake/arm-none-eabi.cmake \
      -DKITTY_TARGET=rt1062
cmake --build build-rt1062
```

By default this builds `kitty_core`, `kitty_platform` and `main.cpp` as objects
and **does not link** the ELF (the MCUXpresso SDK startup, board files and
external-flash linker script are not in the repo yet). After adding the SDK as
described in **`docs/DRIVERS.md`**, configure with `-DKITTY_LINK_FIRMWARE=ON`
to link `nxp_car_v2.elf`.

## What is implemented vs. stubbed

Implemented and host-tested:
- `Pid`, `LineTracker` (old line algorithm without encoders), `PatternDetector`
  (Pearson + crossings, time-based blackout, edge-triggered event), `CameraFusion`,
  `DriveController`, `ObstacleStopper`
- `Params` (all tunables, defaults, reset), `Menu` (21 items, OLED rendering,
  debounce), `Telemetry` frame layout + command decoding, `Car` main loop
- `OledI2c` — complete SSD1306 driver: init sequence, 5x7 font, 1024-byte
  framebuffer, page flush via `II2c`; only the I2C byte transfer is stubbed
- `BrushedMotor` (IN1/IN2 PWM + enable logic), `Servo` (pulse mapping)
- Host simulator: `SimBoard` + `nxp_car_sim` demo; test-suite (`ctest`)

Stubbed — needs MCUXpresso SDK / PCB schematic (full instructions in
**[docs/DRIVERS.md](docs/DRIVERS.md)**):
- `Pins.hpp` — only OLED LPI2C1 pins are confirmed; every other pin is `TBD_*`
- `SystemClock` — SysTick 1 ms interrupt
- `Gpio` — IOMUXC pad config + GPIO registers; `Pwm` — FlexPWM channels
- `Uart` — LPUART init + RX interrupt (telemetry/commands)
- `Lpi2c` — LPI2C1 blocking master (OLED)
- `LineScanCamera` — timer (PIT/QuadTimer) + 12-bit ADC state machine
  (port of old `NXP_Camera`), two cameras
- `Ultrasonic` — TRIG pulse + ECHO edge timestamping (GPT/GPIO IRQ)
- `Board` — clock/pin init hooks; `main.cpp` calls `BOARD_InitBootPins()` /
  `BOARD_InitBootClocks()` once SDK board files are added
- MCUXpresso SDK: startup, vector table, `board/` files from Config Tools,
  W25Q64 FlexSPI NOR config, external-flash linker script

Notes for the first real-car runs:
- `Params::cameraAxis` — confirm which physical camera (A/B) is horizontal once
  mounted; set `lineOffset`, `servoDivider`, `steeringTrim`, etc. in the menu/UART.
- `PatternDetector` — re-record templates for the new horizontal and vertical
  mounts. The built-in default template has **4** crossings at its own mean,
  while `Params::patternMinCrossings` defaults to **5**; either lower the
  minimum (menu item *Pattern min crosses*) or use a sharper template.
- Telemetry frame layout — update the external telemetry viewer to the 56-byte
  v2 frame (`include/kitty/app/Telemetry.hpp`).
