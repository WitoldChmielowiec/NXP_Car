# RT1062 driver generation and integration guide

This document explains how to turn the **stubbed** RT1062 platform layer
(`include/kitty/platform/rt1062/`, `src/platform/rt1062/`) into real firmware
for the new **MIMXRT1062DVJ6B** car, using the official NXP MCUXpresso SDK and
MCUXpresso Config Tools. No vendor code is included in this repository.

Everything above the platform layer (algorithms, app, HAL, OLED framebuffer,
simulator, tests) is already complete and portable. The stubs compile both on
the host and with `arm-none-eabi-g++`, and the host test-suite passes.

---

## 1. What is already done and what is stubbed

| Layer | File(s) | Status |
|---|---|---|
| Algorithms | `src/algorithms/*` | Complete (PID, line tracker, pattern detector, camera fusion, drive controller, obstacle stopper) |
| App | `src/app/*` | Complete (menu, telemetry, UART commands, `Car` orchestrator) |
| HAL | `include/kitty/hal/*` | Complete interfaces: `IBoard`, `IClock`, `IGpio`, `IPwm`, `II2c`, `IMotor`, `IServo`, `IDisplay`, `ILineCamera`, `IUltrasonic`, `IUart` |
| OLED driver | `src/platform/rt1062/OledI2c.cpp` | **Complete** — SSD1306 init, 5x7 font, 21x8 text grid, 1024-byte framebuffer, page flush via `II2c` |
| Motor / servo logic | `src/platform/rt1062/Motor.cpp`, `Servo.cpp` | **Complete** duty/pulse mapping (only PWM/GPIO backends are stubs) |
| Simulator | `include/kitty/platform/sim/`, `src/platform/sim/`, `sim/sim_main.cpp` | Complete host board + demo |
| RT1062: `SystemClock` | `SystemClock.cpp/.hpp` | Stub — needs SysTick |
| RT1062: `Gpio` | `Gpio.cpp/.hpp` | Stub — needs IOMUXC + GPIO |
| RT1062: `Pwm` | `Pwm.cpp/.hpp` | Stub — needs FlexPWM |
| RT1062: `Uart` | `Uart.cpp/.hpp` | Stub — needs LPUART + RX IRQ |
| RT1062: `Lpi2c` | `Lpi2c.cpp/.hpp` | Stub — needs LPI2C master |
| RT1062: `LineScanCamera` | `LineScanCamera.cpp/.hpp` | Stub — needs timer + 12-bit ADC state machine |
| RT1062: `Ultrasonic` | `Ultrasonic.cpp/.hpp` | Stub — needs TRIG pulse + ECHO timing |
| RT1062: `Board` | `Board.cpp/.hpp` | Wiring complete; needs clock/pin init calls |
| Pins | `include/kitty/platform/rt1062/Pins.hpp` | Only OLED LPI2C1 pins (`GPIO_AD_B1_00/01`) are known; rest are `TBD_*` |
| MCUXpresso SDK | not present | Must be generated/downloaded — this document |

> The portable code is also your **reference implementation**: run
> `nxp_car_sim` (see `README.md`) to see the expected control loop, telemetry and
> pattern/obstacle stop behaviour before touching hardware.

---

## 2. Prerequisites

- **ARM GNU toolchain** (`arm-none-eabi-gcc/g++`, newlib). Any recent version
  works; verified with `14.3.1`. Must be on `PATH` (Windows: add
  `...\bin` to `PATH`). `arm-none-eabi-objcopy`, `size`, `gdb` come with it.
- **CMake >= 3.24** and a generator (Ninja, MinGW Makefiles, Unix Makefiles).
- **Git** and **Python 3** (optional, for SDK scripts / `mcuxsdk` manifest tools).
- **MCUXpresso Config Tools** (standalone, free, Windows/Linux/macOS):
  <https://www.nxp.com/design/design-center/software/development-software/mcuxpresso-config-tools>
  — Pins and Clocks tools generate `pin_mux.c/.h` and `clock_config.c/.h`.
- Optional but recommended: **MCUXpresso IDE** or **MCUXpresso for VS Code**
  (can create an SDK project for the EVK with one click and export the board files),
  plus a debug probe (J-Link / CMSIS-DAP / DAPLink) and a flash tool
  (MCUXpresso IDE, `pyocd`, J-Link Commander, or NXP's `blhost`/`elftosb`).

The SDK uses a macro for the exact part (e.g. `CPU_MIMXRT1062DVL6A` on the EVK,
or `CPU_MIMXRT1062DVJ6B` for this BGA part — take the exact string that Config
Tools / SDK Builder emits for `MIMXRT1062DVJ6B`). The part is a 196-pin MAPBGA
with 1 MB on-chip RAM and **no internal flash**; code executes XIP from the
external W25Q64 NOR flash over FlexSPI.

---

## 3. Getting the MCUXpresso SDK for MIMXRT1062

Pick **one** of these routes.

### Option A — MCUXpresso SDK Builder (recommended, easiest on Windows)

1. Open <https://mcuxpresso.nxp.com> (sign in with a free NXP account).
2. Click **Select Development Board**, choose **EVK-MIMXRT1060** (or search
   `MIMXRT1062`), then **Build SDK**.
3. In the configuration dialog:
   - Toolchain: **GCC ARM Embedded**.
   - Include: **All drivers** (or at minimum: `common`, `gpio`, `iomuxc`,
     `clock`, `reset`, `lpuart`, `lpi2c`, `pwm`, `pit`, `gpt`,
     `adc_12b1msps_sar`, `flexspi`, `xip`, plus `CMSIS` and `devices/MIMXRT1062`).
   - Middleware: none needed (no RTOS).
4. **Download** the ZIP (`SDK_2.x.x_EVK-MIMXRT1060.zip`) and extract it to e.g.
   `nxp_car_v2/third_party/mcux-sdk/` (the folder containing `devices/`,
   `drivers/`, `CMSIS/`, `boards/`).

### Option B — GitHub sources

The classic SDK repository is <https://github.com/nxp-mcuxpresso/mcux-sdk>
(it is being superseded by `nxp-mcuxpresso/mcuxsdk`; the directory layout of the
files needed below is the same). Clone shallowly:

```sh
git clone --depth 1 https://github.com/nxp-mcuxpresso/mcux-sdk.git third_party/mcux-sdk
```

Only a subset is needed for this project:

```ini
third_party/mcux-sdk/
├── CMSIS/Core/Include/
├── devices/MIMXRT1062/
│   ├── MIMXRT1062.h, MIMXRT1062_features.h, system_MIMXRT1062.c/.h
│   ├── drivers/          fsl_clock.c/.h, fsl_iomuxc.c/.h, fsl_iomuxc.h, ...
│   ├── gcc/              startup_MIMXRT1062.S, MIMXRT1062xxxxx_flexspi_nor.ld
│   ├── xip/              fsl_flexspi_nor_boot.c/.h
│   └── all_lib_device_MIMXRT1062.cmake (reference)
├── drivers/              common, gpio, lpuart, lpi2c, pwm, pit, gpt,
│                         adc_12b1msps_sar, flexspi, xip (each has fsl_*.c/.h)
└── boards/evkmimxrt1060/
    ├── project_template/ board.c/.h, clock_config.c/.h, pin_mux.c/.h,
    │                     dcd.c/.h, peripherals.c/.h
    └── xip/              evkmimxrt1060_flexspi_nor_config.c/.h
```

### Option C — MCUXpresso IDE / VS Code

Create a new SDK project for **EVK-MIMXRT1060**, then copy from the generated
project: `source/board/*`, `source/startup_MIMXRT1062.S`, `MIMXRT1062xxxxx_flexspi_nor.ld`,
`xip/*`, and the SDK tree it references. The IDE-managed SDK can also be used
directly by pointing `MCUXPRESSO_SDK_DIR` at it (see section 5).

> **Note:** the SDK tree is large; keep it out of git (add
> `third_party/` to `.gitignore`) or pin a specific SDK release if you vendor it.

---

## 4. Board bring-up files (clock, pins, boot header, linker)

The SDK's EVK template provides working clock/board code for the same silicon.
Start from it, then adjust pin muxing to the **new PCB**.

### 4.1 Copy the template files

Create `nxp_car_v2/board/` and copy/adapt from
`boards/evkmimxrt1060/project_template/`:

| File | Purpose | What to change |
|---|---|---|
| `clock_config.c/.h` | `BOARD_BootClockRUN()` — ARM PLL 600 MHz core, AHB/IPG/PERCLK, USB PLL, LPI2C/UART/FlexSPI clock roots | Regenerate with Config Tools **Clocks** tool if your crystal is not 24 MHz or roots differ. Keep 600 MHz core and make sure LPI2C/FlexSPI/UART roots match the driver assumptions. |
| `pin_mux.c/.h` | `BOARD_InitBootPins()` — IOMUXC pad mux + pad control (pull-ups, open-drain, drive strength) | Replace with Config Tools **Pins** output for the new board. **Do not hand-edit** the generated file; regenerate instead. |
| `board.c/.h` | `BOARD_InitBootClocks()`, `BOARD_InitBootPins()`, `BOARD_InitBootPeripherals()`, `BOARD_InitDebugConsole()` | Keep; adjust `BOARD_InitBootPeripherals()` if you add SDK peripherals there (camera timers, etc.). `BOARD_InitDebugConsole()` is useful for early `printf` bring-up over the debug LPUART. |
| `dcd.c/.h` | On-chip RAM / external memory controller init executed by the boot ROM before XIP | For a flash-only car you normally do **not** need SDRAM/SEMC; keep the EVK DCD and `XIP_BOOT_HEADER_DCD_ENABLE=1`, or disable DCD (`XIP_BOOT_HEADER_DCD_ENABLE=0`) if you don't use external RAM. |
| `xip/evkmimxrt1060_flexspi_nor_config.c/.h` | FlexSPI NOR configuration + LUT used by the boot ROM to read the W25Q64 | Adapt to **W25Q64** (see 4.3), rename to e.g. `w25q64_flexspi_nor_config.c/.h`. |
| `gcc/startup_MIMXRT1062.S` | Reset handler, vector table, data/bss init, FPU enable, calls `main` | Use as shipped; add IRQ handler names if you use custom handlers (see 4.5). |
| `gcc/MIMXRT1062xxxxx_flexspi_nor.ld` | Linker script: boot header at `0x60000000`, XIP text at `0x60002000`, RAM regions | Use as shipped; check the RAM regions against your memory usage (1 MB total on RT1062: ITCM/DTCM + configurable OCRAM). |
| `devices/MIMXRT1062/system_MIMXRT1062.c/.h` | `SystemInit()`, `SystemCoreClockUpdate()` | Use as shipped. |

### 4.2 Generate `pin_mux.c` with MCUXpresso Config Tools

1. Start **Config Tools → Pins** and create a configuration for
   `MIMXRT1062DVJ6B` (196-MAPBGA). Alternatively open an EVK example
   (`MIMXRT1060-EVK.mex`) and change the board/package.
2. Add the signals from the new schematic. Already known:
   - **OLED (LPI2C1)**: `GPIO_AD_B1_00` → `LPI2C1_SCL`, ALT0, open-drain
     (pad config from Config Tools, e.g. open-drain + 100 kΩ? — use the value
     Config Tools selects for I2C and add external 4.7 kΩ pull-ups on the PCB);
     `GPIO_AD_B1_01` → `LPI2C1_SDA`, ALT0, open-drain. Speed 400 kHz.
   - **Debug/telemetry UART**: choose an LPUART instance (EVK debug console is
     `LPUART1` on `GPIO_AD_B0_12/13`; pick any free LPUART1..8 pads on your PCB)
     → TX/RX, ALT mode from Config Tools.
   - **Drive motor H-bridge**: two FlexPWM channels (e.g. `FLEXPWM1_0_A` / `FLEXPWM1_1_A`
     or `FLEXPWM2_...`) for IN1/IN2, plus a GPIO output for the enable pin.
     Any FlexPWM channel can be routed to many pads via IOMUXC ALT muxing.
   - **Steering servo**: one FlexPWM channel (50 Hz; may be 200 Hz for newer
     servos — see `Servo::PulseConfig` in `Board.cpp`).
   - **Menu buttons** (4×): GPIO inputs with internal pull-ups (active low).
     Pick pads in the same GPIO port where possible; note which GPIO
     `IRQn`/combined handler applies (`GPIO1_Combined_0_15_IRQn` etc.).
   - **Status LED**: GPIO output.
   - **Cameras A/B**: each needs two GPIO outputs (`CLK`, `SI`, driven by the
     camera timer ISR) and one analog input routed to **ADC1 or ADC2**. Pick
     pads from the RT1062 ADC pin list that are bonded out on the 196-MAPBGA
     and reachable by a timer (any GPIO can be toggled by software in the ISR,
     so CLK/SI can be any GPIO; the ADC input must be an ADC-capable pad).
   - **Ultrasonic** (optional): one GPIO output (`TRIG`), one GPIO input
     (`ECHO`, edge interrupt capable — any GPIO is) or a GPT input-capture pad.
3. Export **Pins** → `pin_mux.c` / `pin_mux.h` into `nxp_car_v2/board/`.
   Regenerate whenever the schematic changes.

Record the same pad names + ALT modes in `include/kitty/platform/rt1062/Pins.hpp`
(replace every `TBD_*`). `Pins.hpp` is only consumed by `Board.cpp`; the drivers
will map those names to SDK pads (see the table in section 6.2).

Recommended `Pins.hpp` fill-in table (fill the right column from the schematic):

| Constant | Signal | SDK pad / ALT from Config Tools |
|---|---|---|
| `kOledScl` | LPI2C1_SCL | `GPIO_AD_B1_00` / ALT0 (known) |
| `kOledSda` | LPI2C1_SDA | `GPIO_AD_B1_01` / ALT0 (known) |
| `kCamA_Clk`, `kCamA_Si` | Camera A CLK/SI GPIO outputs | `TBD` |
| `kCamA_AdcCh` | Camera A analog → ADC channel | `TBD` (ADC1/ADC2 channel number) |
| `kCamB_Clk`, `kCamB_Si`, `kCamB_AdcCh` | Camera B | `TBD` |
| `kMotorForwardPwm`, `kMotorBackwardPwm` | FlexPWM A/B channels | `TBD` |
| `kMotorEnablePin` | H-bridge enable GPIO | `TBD` |
| `kServoPwm` | FlexPWM channel | `TBD` |
| `kButtonPage/Plus/Minus/Run` | GPIO inputs, pull-up | `TBD` |
| `kUltrasonicTrigger`, `kUltrasonicEcho` | GPIO out / GPIO in (edge IRQ) | `TBD` |
| `kUartTelemetry` | LPUART TX/RX | `TBD` |
| `kStatusLed` | GPIO output | `TBD` |

### 4.3 External W25Q64 flash configuration (FlexSPI NOR / XIP)

The EVK ships with an **IS25WP064A** (64 Mbit = 8 MB) on FlexSPI; the new board
has a **W25Q64** (64 Mbit = 8 MB, e.g. W25Q64JV). Both are 3-byte-address
(24-bit) SPI NOR with 256-byte pages and 4 KB sectors, so the EVK
configuration is a good starting point, but the LUT commands and JEDEC/status
details differ:

1. Copy `boards/evkmimxrt1060/xip/evkmimxrt1060_flexspi_nor_config.c/.h` and
   rename to `w25q64_flexspi_nor_config.c/.h` (keep the symbol names expected by
   the SDK helpers, e.g. `customLUT` / `flexspi_nor_config` as used by
   `fsl_flexspi_nor_boot.c` and the boot header).
2. Update `flexspi_nor_config_t`:
   - `memConfig.deviceType = kFLEXSPI_DeviceType_SerialNOR` (or hyperflash off),
     `sflashPadType = kFLEXSPI_Serial_1Pad` if you start with single-bit read
     (`0x03`) or `kFLEXSPI_Serial_4Pads` for quad (`0xEB`),
     `serialClksPerFrame = 8`, `serialClockFrequency` = FlexSPI clock in kHz
     (start conservative, e.g. 30–60 MHz; W25Q64JV is rated higher — check its
     datasheet), `csInterval`, `busyOffset = 0`, `busyBitPolarity = 0`,
     `pageSize = 256`, `sectorSize = 4096`, `blockSize = 65536`,
     `flashSize = 8 * 1024 * 1024`, `isUniformBlockSize = true`.
   - `lookupTable`: adapt from the EVK config. For W25Q64:
     - Read (`0x03`, single) / Fast Read (`0x0B`, 1 dummy byte) /
       Quad Read (`0xEB`, 4 or 6 dummy cycles depending on clock — check
       W25Q64JV datasheet, and note the EVK LUT may need `dummy` values changed).
     - Page Program `0x02`, Sector Erase `0x20`, Block Erase `0xD8`,
       Chip Erase `0xC7`/`0x60`, Read Status Register 1 `0x05`, Write Enable `0x06`,
       Write Status Register 2 `0x31` (for Quad Enable — QE bit is in SR2 on
       W25Q64; many boards have it preset, verify with a status read).
     - `sequenceIndex` values must match `FLEXSPI_SequenceID` expectations in
       the SDK (`0 = read`, `1 = read status`, `2 = write enable`, etc. as used
       by `flexspi_nor_flash_ops`).
3. Verify with the SDK `flexspi_nor_flash_ops` / `flexspi` example:
   read the JEDEC ID (`0x9F` → expect `0xEF 0x40 0x17` for W25Q64JV, or
   `0xEF 0x40 0x16` for W25Q64FV), erase a sector, program and read back. Only
   after that flash the application and test XIP.
4. If you prefer to defer flash tuning: you can boot RAM-only images
   (`MIMXRT1062xxxxx_ram.ld`, download via debug probe) while bringing up the
   rest, then switch to the FlexSPI NOR linker script + boot header.

### 4.4 Boot header and linker script

- `fsl_flexspi_nor_boot.c` provides the boot header (`FLEXSPI2_NOR` config
  pointer, image length, entry `ResetISR` at `0x60002000`). Keep it in the
  firmware sources (or use the `xip` project template).
- Linker script `MIMXRT1062xxxxx_flexspi_nor.ld` puts the boot header at
  `0x60000000` and code/rodata in XIP flash at `0x60002000`. Pass it with
  `-T` (section 5).
- If the board uses external SDRAM/SEMC, add the SEMC init to `dcd.c` or a
  custom linker script — not required for the baseline car.

### 4.5 Startup and interrupt vectors

The startup assembly defines a weak vector table. To implement an interrupt:

1. In the driver `.cpp`, define a plain C handler:
   ```cpp
   extern "C" void LPUART1_IRQHandler(void) { /* ... */ }
   ```
   The linker overrides the weak startup symbol automatically (name must match
   `startup_MIMXRT1062.S`).
2. Enable the IRQ in the driver: `NVIC_EnableIRQ(LPUART1_IRQn)` (or
   `EnableIRQ(...)` from `fsl_common.h`, which also sets priority).
3. Set a sensible priority (`NVIC_SetPriority(IRQn, n)`) — see section 7.
4. Remember the default handler names used by this project:
   `SysTick_Handler`, `LPUARTx_IRQHandler`, `PITx_IRQHandler` (or
   `QTIMERx_IRQHandler`), `GPIO1_Combined_0_15_IRQHandler` /
   `GPIO1_Combined_16_31_IRQHandler` (port interrupts), `GPIO1_IRQHandler`
   (older SDK style, per-pin interrupts), and `FLEXPWMx_...` only if you use PWM
   interrupts (not needed for duty updates).

---

## 5. Integrating the SDK into CMake (`KITTY_TARGET=rt1062`)

The project currently declares `project(nxp_car_v2 LANGUAGES CXX)`; the SDK is
C + ASM, so add `C` and `ASM` languages and a dedicated SDK block in
`CMakeLists.txt` (or a new `cmake/mcuxpresso_sdk.cmake` included from it).

### 5.1 Example CMake block

```cmake
# --- top of CMakeLists.txt ---
project(nxp_car_v2 LANGUAGES C CXX ASM)

# --- inside the rt1062 branch ---
set(MCUXPRESSO_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/mcux-sdk"
    CACHE PATH "Root of the MCUXpresso SDK (contains devices/ and drivers/)")
set(KITTY_BOARD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/board")

# CPU macro emitted by Config Tools / SDK Builder for MIMXRT1062DVJ6B:
set(KITTY_CPU_MACRO "CPU_MIMXRT1062DVJ6B")

add_library(kitty_sdk STATIC
    # board + startup + boot header
    ${KITTY_BOARD_DIR}/board.c
    ${KITTY_BOARD_DIR}/clock_config.c
    ${KITTY_BOARD_DIR}/pin_mux.c
    ${KITTY_BOARD_DIR}/dcd.c
    ${KITTY_BOARD_DIR}/w25q64_flexspi_nor_config.c
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/gcc/startup_MIMXRT1062.S
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/system_MIMXRT1062.c
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/xip/fsl_flexspi_nor_boot.c
    # device drivers used by this project
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/drivers/fsl_clock.c
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/drivers/fsl_iomuxc.c
    ${MCUXPRESSO_SDK_DIR}/drivers/common/fsl_common.c
    ${MCUXPRESSO_SDK_DIR}/drivers/common/fsl_common_arm.c
    ${MCUXPRESSO_SDK_DIR}/drivers/gpio/fsl_gpio.c
    ${MCUXPRESSO_SDK_DIR}/drivers/lpuart/fsl_lpuart.c
    ${MCUXPRESSO_SDK_DIR}/drivers/lpi2c/fsl_lpi2c.c
    ${MCUXPRESSO_SDK_DIR}/drivers/pwm/fsl_pwm.c
    ${MCUXPRESSO_SDK_DIR}/drivers/pit/fsl_pit.c
    ${MCUXPRESSO_SDK_DIR}/drivers/gpt/fsl_gpt.c
    ${MCUXPRESSO_SDK_DIR}/drivers/adc_12b1msps_sar/fsl_adc.c
    ${MCUXPRESSO_SDK_DIR}/drivers/flexspi/fsl_flexspi.c
)
target_compile_definitions(kitty_sdk PUBLIC
    ${KITTY_CPU_MACRO}
    XIP_BOOT_HEADER_ENABLE=1
    XIP_EXTERNAL_FLASH=1
    XIP_BOOT_HEADER_DCD_ENABLE=1      # set 0 if you drop dcd.c
    SKIP_SYSCLK_INIT=0
)
target_include_directories(kitty_sdk PUBLIC
    ${KITTY_BOARD_DIR}
    ${MCUXPRESSO_SDK_DIR}/CMSIS/Core/Include
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062
    ${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/drivers
    ${MCUXPRESSO_SDK_DIR}/drivers/common
    ${MCUXPRESSO_SDK_DIR}/drivers/gpio
    ${MCUXPRESSO_SDK_DIR}/drivers/lpuart
    ${MCUXPRESSO_SDK_DIR}/drivers/lpi2c
    ${MCUXPRESSO_SDK_DIR}/drivers/pwm
    ${MCUXPRESSO_SDK_DIR}/drivers/pit
    ${MCUXPRESSO_SDK_DIR}/drivers/gpt
    ${MCUXPRESSO_SDK_DIR}/drivers/adc_12b1msps_sar
    ${MCUXPRESSO_SDK_DIR}/drivers/flexspi
)
# SDK is C code; compile it with the same Cortex-M7 flags as the firmware.
target_compile_options(kitty_sdk PRIVATE ${KITTY_CORTEX_M7_FLAGS}
    -ffunction-sections -fdata-sections -fno-common)

# Link the firmware ELF (enable with -DKITTY_LINK_FIRMWARE=ON)
target_link_libraries(nxp_car_v2 PRIVATE kitty_platform kitty_sdk)
set(KITTY_LINKER_SCRIPT
    "${MCUXPRESSO_SDK_DIR}/devices/MIMXRT1062/gcc/MIMXRT1062xxxxx_flexspi_nor.ld")
target_link_options(nxp_car_v2 PRIVATE
    ${KITTY_CORTEX_M7_FLAGS}
    -T${KITTY_LINKER_SCRIPT}
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/nxp_car_v2.map
    -specs=nano.specs -specs=nosys.specs
    -u _printf_float)
```

Notes:
- The toolchain file already sets `-mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16
  -mfloat-abi=hard` globally; the same flags are used for C, C++ and ASM.
- `-fno-exceptions -fno-rtti` is set for our C++ targets only; keep the SDK as
  plain C.
- `-u _printf_float` is only needed if you call `printf` with `%f` for bring-up
  debug; remove it for the final image if you want to save flash.
- Flash/OBJCOPY helpers (optional):
  ```cmake
  add_custom_command(TARGET nxp_car_v2 POST_BUILD
      COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:nxp_car_v2>
              ${CMAKE_CURRENT_BINARY_DIR}/nxp_car_v2.bin
      COMMAND ${CMAKE_SIZE} $<TARGET_FILE:nxp_car_v2>)
  ```
- Keep `KITTY_LINK_FIRMWARE=OFF` (default) until the SDK files exist: the build
  then compiles `kitty_core`, `kitty_platform` and `main.cpp` as objects with
  the ARM toolchain and succeeds without linking.

### 5.2 `main.cpp` with board init

Once the SDK is present, initialize clocks and pins before `Board` is used:

```cpp
#include "kitty/app/Car.hpp"
#include "kitty/platform/rt1062/Board.hpp"

extern "C" {
#include "board.h"
#include "clock_config.h"
#include "pin_mux.h"
}

int main() {
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    // Optional early debug only: BOARD_InitDebugConsole();

    kitty::rt1062::Board board;
    kitty::Car          car{board};

    car.init();
    for (;;) {
        car.proc();
    }
    return 0;
}
```

Do **not** call `BOARD_InitDebugConsole()` in the final firmware if the debug
LPUART shares pads with other functions; the car's telemetry UART is initialized
by `Uart::init()`.

### 5.3 SysTick wiring

`SystemClock` is owned by `Board`, but `SysTick_Handler` needs access to it.
Add an `init()`/`attach()` member (or a file-static pointer set by `Board::init()`):

```cpp
// SystemClock.hpp
void init(uint32_t coreClockHz);   // calls SysTick_Config(coreClockHz / 1000U)

// SystemClock.cpp
extern "C" void SysTick_Handler(void) {
    g_systemClock->onSysTick();
}

void SystemClock::init(uint32_t coreClockHz) {
    g_systemClock = this;
    SysTick_Config(coreClockHz / 1000U); // 1 ms tick, from CMSIS
}

uint32_t SystemClock::micros() {
    return millis_ * 1000u + (SysTick->LOAD - SysTick->VAL) / (SystemCoreClock / 1000000u);
}
```

Call `clock_.init(SystemCoreClock)` as the **first** line of `Board::init()`
(after `BOARD_InitBootClocks()` in `main` sets `SystemCoreClock`). For
`delayMs`, prefer `SDK_DelayAtLeastUs(ms * 1000u, SystemCoreClock)` (busy wait
that works even before SysTick is running) or a `millis()` loop.

---

## 6. Driver-by-driver implementation notes

Each stub has `TODO(hw)` markers. Below are the exact SDK APIs, data flow, and
code sketches. Include headers with `extern "C" { #include "fsl_xxx.h" }` (or
wrap them in your own `.c`-style facade) because the SDK headers are C.

### 6.1 `SystemClock` → SysTick

- APIs: CMSIS `SysTick_Config()`, `SysTick`, `SystemCoreClock` (updates via
  `SystemCoreClockUpdate()` after clock changes).
- Keep the software `millis_` counter incremented in `SysTick_Handler` (ISR is
  short). Guard 32-bit reads only if you need atomicity; Cortex-M7 32-bit reads
  are atomic, so `millis()` is fine.
- `micros()`: compute sub-millisecond from `SysTick->VAL` as above, or maintain
  a 1 MHz hardware timer (GPT) later if needed for ultrasonic accuracy.
- Verify: blink `statusLed` every 500 ms on the bench; telemetry `timestampMs`
  should advance ~20 ms per frame.

### 6.2 `Gpio` → IOMUXC + GPIO

The current class stores the pad name as a string (`"GPIO_AD_B1_00"` etc.).
Simplest robust approach: introduce a compile-time pin descriptor table:

```cpp
// Pins map (fill from Config Tools pin_mux.c; one entry per pad used).
struct PinId {
    GPIO_Type*  gpio;
    uint32_t    pin;          // 0..31
    uint32_t    muxRegister;  // IOMUXC_<pad>_<signal> mux constants or raw addr
    uint32_t    muxMode;
    uint32_t    padConfig;    // IOMUXC pad control value from Config Tools
};
```

Recommended: replace `const char* padName` in `Gpio`/`Pwm`/`Uart`/`Lpi2c`/
`LineScanCamera`/`Ultrasonic` constructors with a small `PinId`/enum resolved in
`Board.cpp` (or keep strings and translate via a lookup table in one
`.cpp`). Pinmux itself is already done by `BOARD_InitBootPins()`; `Gpio::init()`
then only needs to configure the GPIO direction:

```cpp
void Gpio::init() {
    gpio_pin_config_t cfg{};
    cfg.direction   = output_ ? kGPIO_DigitalOutput : kGPIO_DigitalInput;
    cfg.outputLogic = 0;
    cfg.interruptMode = kGPIO_NoIntmode;
    GPIO_PinInit(pin.gpio, pin.pin, &cfg);   // direction + data register
    // Pull-up is set in pin_mux.c by IOMUXC_SetPinConfig:
    //   IOMUXC_SW_PAD_CTL_PAD_PUE_MASK | IOMUXC_SW_PAD_CTL_PAD_PULL_UP ...
    // (use the exact value Config Tools generated for the pad).
}

void Gpio::write(bool high) { GPIO_PinWrite(pin.gpio, pin.pin, high ? 1u : 0u); }
bool Gpio::read()          { return GPIO_PinRead(pin.gpio, pin.pin) != 0u; }
void Gpio::toggle()        { GPIO_PortToggle(pin.gpio, 1u << pin.pin); }
```

- `GPIO_PinWrite`/`GPIO_PinRead` are inline accesses to `DR`/`PSR`.
- Buttons are active low with internal pull-ups: `read() == false` means
  pressed (the app already treats `low` as pressed). Make sure `pin_mux.c`
  configures `PUE` + pull-up (not keeper) for the button pads; otherwise
  floating pins will bounce.
- For `read()` on output pads: `GPIO_PinRead` reads the pad level (`PSR`); for
  input pads it reads the pin. That is fine for status LED/TRIG as well.
- `padName_` string can be kept only for diagnostics; the driver should use the
  resolved `PinId`.

### 6.3 `Pwm` → FlexPWM

- SDK driver: `drivers/pwm/fsl_pwm.h/.c` (`PWM_Type *` = `PWM1..PWM4`, each has
  4 submodules `kPWM_Module_0..3`, each with `kPWM_PwmA`, `kPWM_PwmB`,
  `kPWM_PwmX`).
- Extend `Pwm` to store the FlexPWM base, submodule and channel (resolve from
  `channelName_`/a `PinId`-like descriptor), or pass them in the constructor.
- Init sequence (edge-aligned, high-true, 0 % duty):

```cpp
pwm_config_t cfg;
PWM_GetDefaultConfig(&cfg);
cfg.prescale = kPWM_Prescale_Divide_1;
cfg.clockSource = kPWM_ClockSelect; // or default from PWM_GetDefaultConfig
cfg.reloadLogic = kPWM_ReloadPwmFullCycle;
cfg.enableDebugMode = true;
const uint32_t srcClockHz = CLOCK_GetFreq(kCLOCK_IpgClk); // FlexPWM input clock on RT106x
PWM_Init(base, subModule, &cfg);

pwm_signal_param_t ch{};
ch.pwmChannel = kPWM_PwmA;              // or kPWM_PwmB
ch.level      = kPWM_HighTrue;
ch.dutyCyclePercent = 0;                // 0..100
PWM_SetupPwm(base, subModule, &ch, 1, kPWM_EdgeAligned, frequencyHz_, srcClockHz);
PWM_SetPwmLdok(base, kPWM_Control_Module_0 /* bit for subModule */, true);
PWM_StartTimer(base, kPWM_Control_Module_0 /* bit for subModule */);
```

  For two channels on the **same** submodule (e.g. motor IN1/IN2 on A and B),
  call `PWM_SetupPwm` once with an array of both `pwm_signal_param_t` entries so
  they share the same period (`VAL1`). For duty updates:
  `PWM_UpdatePwmDutycycle(base, subModule, channel, kPWM_EdgeAligned, percent)`
  (`percent = lroundf(duty * 100.0f)`, or write `VAL2/VAL3` directly for 0.1 %
  resolution) followed by `PWM_SetPwmLdok(...)`. Alternatively use
  `PWM_UpdatePwmDutycycleHighAccuracy` with `dutyCycle` in 0..10000 for finer
  steps (check your SDK version).
- `enable(bool)`: set/clear the channel mask bit in `base->MASK` or use
  `PWM_SetPwmOutputMask`; simpler: drive duty to 0 and disable the module
  timer when all channels are off. For the motor the `enable` GPIO is the
  hardware safety; for the servo `Servo::disable()` sets duty 0 (the pin stays
  low, which is safe for typical servos).
- Frequency: motor PWM in `Board.cpp` is created at 20 kHz (above audible,
  fine for H-bridges; verify the driver accepts it); servo at 50 Hz (or change
  to 200 Hz + `Servo::PulseConfig` if the new servo is digital/200 Hz).
- Verify: scope the output; check duty follows the menu/tuning changes.

### 6.4 `Uart` → LPUART (+ RX interrupt)

- SDK driver: `drivers/lpuart/fsl_lpuart.h/.c`.
- Init (e.g. `LPUART1`; choose the instance/pads from `Pins.hpp`):

```cpp
lpuart_config_t cfg;
LPUART_GetDefaultConfig(&cfg);
cfg.baudRate_Bps = baudRate_;
cfg.enableTx = true;
cfg.enableRx = true;
cfg.rxIdleType = kLPUART_IdleTypeStartBit;      // optional
const uint32_t srcClockHz = CLOCK_GetClockRootFreq(kCLOCK_UartClkRoot);
LPUART_Init(base, &cfg, srcClockHz);
LPUART_EnableInterrupts(base, kLPUART_RxDataRegFullInterruptEnable |
                               kLPUART_RxOverrunInterruptEnable);
NVIC_SetPriority(irq, 5);
NVIC_EnableIRQ(irq);
```

- ISR (one tiny handler per instance; use a file-static `Uart*` pointer):

```cpp
extern "C" void LPUART1_IRQHandler(void) {
    const uint32_t flags = LPUART_GetStatusFlags(LPUART1);
    if (flags & kLPUART_RxOverrunFlag) {
        LPUART_ClearStatusFlags(LPUART1, kLPUART_RxOverrunFlag);
    }
    if (flags & kLPUART_RxDataRegFullFlag) {
        const uint8_t b = LPUART_ReadByte(LPUART1);
        g_uart->onRxByte(b); // calls rxCallback_(rxContext_, b)
    }
}
```

- `write(uint8_t)`: `LPUART_WriteByte(base, byte)`. For speed, `write(const
  uint8_t*, len)` should fill the TX FIFO in a loop
  (`while (!(LPUART_GetStatusFlags(base) & kLPUART_TxDataRegEmptyFlag)) {}`
  then `LPUART_WriteByte`), or send the whole 56-byte telemetry frame with a
  blocking loop at 921600 baud (~0.6 ms) — acceptable; a DMA/IRQ TX ring is a
  later optimization. Keep TX blocking so frames are not interleaved.
- Telemetry output is binary v2 (56 bytes, see `Telemetry.hpp`); with a USB-TTL
  adapter you can verify bytes with any serial terminal/hex viewer or decode
  them with a small script.
- Commands `r`, `s`, `x`, `+/-`, etc. are handled in `Telemetry::handleCommand`
  — no driver work needed beyond forwarding RX bytes to the callback.
- Check baud generator error: `srcClockHz` must be the **UART clock root**
  (`CLOCK_GetClockRootFreq(kCLOCK_UartClkRoot)`), not the core clock. If you
  see garbage, print `srcClockHz` once via a debugger or re-check
  `clock_config.c`.

### 6.5 `Lpi2c` → LPI2C1 master (OLED)

- Pins are fixed: `GPIO_AD_B1_00` = LPI2C1_SCL, `GPIO_AD_B1_01` = LPI2C1_SDA,
  ALT0, open-drain, external pull-ups on PCB.
- SDK driver: `drivers/lpi2c/fsl_lpi2c.h/.c`.

```cpp
lpi2c_master_config_t cfg;
LPI2C_MasterGetDefaultConfig(&cfg);
cfg.baudRate_Hz = speedHz_;              // 400000
cfg.enableMaster = true;
const uint32_t srcClockHz = CLOCK_GetClockRootFreq(kCLOCK_Lpi2cClkRoot);
LPI2C_MasterInit(LPI2C1, &cfg, srcClockHz);

bool Lpi2c::write(uint8_t address, const uint8_t* data, std::size_t length) {
    lpi2c_master_transfer_t t{};
    t.flags         = kLPI2C_TransferDefaultFlag;
    t.slaveAddress  = address;
    t.direction     = kLPI2C_Write;
    t.subaddress    = 0;
    t.subaddressSize = 0;
    t.data          = const_cast<uint8_t*>(data);
    t.dataSize      = length;
    return LPI2C_MasterTransferBlocking(LPI2C1, &t) == kStatus_Success;
}
```

- `LPI2C_MasterTransferBlocking` is self-contained (start + send + stop, handles
  NAK/timeout); no IRQ needed. `OledI2c` calls `write()` with a leading control
  byte `0x00` (commands) or `0x40` (data), which is exactly the SSD1306 I2C
  format — no change needed in `OledI2c`.
- If the panel is at `0x3D` (SA0 high), pass `0x3D` to `OledI2c` in `Board.cpp`.
- Timing: `OledI2c::init()` sends the 25-byte init sequence + clears + flushes
  8 pages (each page = 4 command bytes + 129 data bytes → 16 transfers,
  ~25 ms at 400 kHz). `Menu` calls `show()` only on redraws; that is fine for a
  pre-race menu. If you want faster refreshes, modify `OledI2c::show()` to use
  the horizontal addressing mode (already set in the init sequence) and send
  all 1024 bytes in a single 1025-byte transfer (~24 ms at 400 kHz — roughly
  the same, but fewer transactions; the panel's wire time is the limit).
- Test: `OledI2c` init + `clear` + `print("Hello")` + `show()` before starting
  the app; verify the I2C bus with a scope/logic analyzer (ACK at 0x3C).

### 6.6 `OledI2c` (already implemented)

No SDK work required beyond `Lpi2c`. The framebuffer/text-grid tests in
`tests/PlatformTests.cpp` cover init, text wrap and page flush. Panel assumption:
SSD1306-compatible 128x64 with I2C address `0x3C`; if a different controller
(SH1106) is fitted, check the init sequence (`0x20,0x00` horizontal addressing
is supported by SH1106 too, but page/column commands differ slightly) and the
`kFont5x7` layout.

### 6.7 `LineScanCamera` → timer + 12-bit ADC state machine (biggest task)

The old car's camera (`targets/MKV/NXP_hal/NXP_camera.cpp`) is a 128-pixel
line-scan sensor with **SI** (start/integration pulse) and **CLK** (pixel clock)
driven by the MCU, and an analog output sampled by the ADC once per pixel. On
the old MKV it was driven by a PIT interrupt at `cameraPitFrequency = 50 kHz`
(state machine in the ISR, HSADC 8-sample averaging per pixel), producing one
128-pixel frame every ~5 ms (268 PIT ticks per frame in the old timing).

Target design on RT1062:

1. **Timer**: use one PIT channel per camera (`PIT0`/`PIT1`; PIT has 4
   channels) or two QuadTimers if you need higher resolution. PIT source
   clock: `CLOCK_GetFreq(kCLOCK_IpgClk)` on RT106x (verify with your SDK's
   `pit` example). Period for a 100 kHz tick = `srcHz / 100000 - 1`; adjust to
   replicate the old 50 kHz PIT state-machine rate.
2. **GPIO**: `CLK` and `SI` are plain GPIO outputs (any pads; see Pins.hpp).
   Drive them with `GPIO_PinWrite` directly inside the ISR (avoid `Gpio`
   virtual calls in an ISR if you care about jitter; keep a small
   `CameraHw{GPIO_Type* port, uint32_t pin}` struct).
3. **ADC**: RT1062 has ADC1/ADC2 12-bit SAR (`drivers/adc_12b1msps_sar`).
   Initialize each ADC used:

   ```cpp
   adc_config_t acfg;
   ADC_GetDefaultConfig(&acfg);
   acfg.resolution = kADC_Resolution12Bit;
   acfg.enableHighSpeed = true;        // optional
   acfg.clockSource = kADC_ClockSourceIPGDiv2;
   acfg.clockDriver = kADC_ClockDriver1; // check ADC clock limits vs IPG clock
   ADC_Init(ADC1, &acfg);
   ADC_SetHardwareAverageConfig(ADC1, kADC_HardwareAverageCount8); // old 8-sample averaging
   ADC_DoAutoCalibration(ADC1);
   ```

   Per-pixel conversion in software trigger mode:

   ```cpp
   adc_channel_config_t ccfg{};
   ccfg.channelNumber = adcChannel;                  // from Pins.hpp
   ccfg.enableInterruptOnConversionCompleted = false;
   ADC_SetChannelConfig(ADC1, 0U, &ccfg);            // triggers conversion (group 0)
   // wait for COCO (short poll, or use ADC IRQ / ADC_ETC if you prefer):
   while (ADC_GetChannelStatusFlags(ADC1, 0U) == 0U) {}
   const uint32_t raw = ADC_GetChannelConversionValue(ADC1, 0U); // 0..4095
   ```

   **Careful:** the ADC wait must be shorter than the PIT tick, otherwise the
   ISR overruns. At 100 kHz tick (10 µs) a 12-bit SAR conversion at ~10–20 MHz
   ADCK with 8-sample averaging is ~4–8 µs — tight. Check the numbers: reduce
   averaging to 4 samples (`kADC_HardwareAverageCount4`), use a faster ADCK
   (`kADC_ClockSourceIPG` with the divider), or trigger the ADC via ADC_ETC
   from the timer and read results in the next tick (double-buffered), or use
   one PIT tick per pixel edge rather than 2. Port the old state machine's
   exact tick ratios (`SET_CLOCK_PIN` / `RESET_CLOCK_PIN` steps) and tune the
   PIT frequency so each frame takes ~5 ms and the ADC settles.
4. **State machine**: port `NXP_camera.cpp`:
   - `IDLE` → on start: set `SI` high for the integration time (old code: SI
     pulse) and load `currentPixelIndex = 0`.
   - For each pixel: drive CLK high/low (old code sets CLK high in
     `SET_CLOCK_PIN`, starts ADC conversion then CLK low in `RESET_CLOCK_PIN`),
     store `raw >> 4` (12-bit → 8-bit) or keep 12-bit as `uint16_t` in
     `LineFrame` (the algorithm uses relative brightness; both work — the
     simulator uses 0..255 values; scale 12-bit `raw` to 0..255 or 0..4095
     consistently; `LineTracker` is scale-invariant, telemetry `brightness`
     just reports the mean).
   - After 128 pixels: swap the completed frame into `frame_` and set
     `ready_ = true` (make it `volatile bool` or `std::atomic<bool>`); main loop
     `readFrame()` copies and clears `ready_`. Use **double buffering**: the
     ISR must not write into the buffer `readFrame()` is copying. With two
     IRQs (two cameras), each ISR writes only its own buffer; `readFrame()`'s
     copy of 256 bytes is a few µs, but a frame in progress could be
     overwritten mid-copy if `ready_` is set while copying — so keep two
     buffers per camera (`work_`, `readyBuffer_`) and swap pointers/indices
     under a brief interrupt disable (`__disable_irq()` / `__enable_irq()`),
     or set `ready_` only at frame end and copy with IRQs disabled.
5. **Two cameras**: PIT0/PIT1 (or QuadTimer1/2), separate GPIO pairs, separate
   ADC instances if possible (`ADC1` for camera A, `ADC2` for camera B), or
   time-multiplex ADC channels if both cameras share one ADC. Separate ADCs
   avoid contention and let both ISRs run independently. IRR priorities should
   be high (e.g. 2–3), SysTick lowest.
6. **Interrupt load**: a camera ISR at ~100 kHz with ~1–2 µs of work is ~10–20 %
   CPU; with two cameras ~20–40 % — fine at 600 MHz. Do not call `Gpio::write`
   or heavy abstractions inside the ISR; use cached `GPIO_Type*`/pin.
7. **Bring-up test**: before running the car, dump raw frames over the
   telemetry UART with a small test loop (e.g. fill `LineFrame` from the camera
   and print 128 values via a debug `printf` over `BOARD_InitDebugConsole()`),
   verify the line scan looks like a line (bright background, dark line) and
   adjust exposure/integration (SI pulse width) and threshold parameters.
8. **Templates**: with the new camera mounts, record the stop-pattern template
   over UART (or reuse the simulator's approach) and replace
   `PatternDetector::defaultTemplate()` (or pass a custom template span to the
   `PatternDetector(Template)` constructor per camera). Note: the built-in
   default template has **4** dark↔bright crossings at its own mean brightness,
   while the default `Params::patternMinCrossings` is **5** — for the old
   template either lower the minimum (menu item *Pattern min crosses* or
   `Params::patternMinCrossings = 4`) or use a sharper template.

### 6.8 `Ultrasonic` → HC-SR04 (TRIG + ECHO timing)

Two implementation options:

**A. GPT input capture (most accurate, no jitter):**
- `GPT1` with `kGPT_ClockSource_HighFreq` (24 MHz XTAL) or `kGPT_ClockSource_Periph`
  (verify frequency with `CLOCK_GetFreq`), free-running counter.
- Use GPT capture pins (`GPT1_CAPTURE1/2` via IOMUXC) with
  `GPT_SetInputOperationMode()` and capture interrupt; or use GPIO edge interrupt
  (option B) with GPT as the timestamp source (`GPT_GetCurrentTimerCount`).

**B. GPIO edge interrupt + `SystemClock::micros()` (simplest, matches old SR04):**
- Trigger: drive `TRIG` low, wait ~2 µs, high for 10 µs (`SDK_DelayAtLeastUs(10, SystemCoreClock)`),
  low. Do this from a periodic timer (e.g. `PIT2` at 50–100 ms, or a `millis()`
  schedule in the main loop/OEM), not from an ISR blocking for 10 µs.
- Echo: configure the ECHO pin as GPIO input with `GPIO_SetPinInterruptConfig(port, pin,
  kGPIO_InterruptEitherEdge)`; enable the port interrupt
  (`GPIO_PortEnableInterrupts` / `NVIC_EnableIRQ(GPIO1_Combined_0_15_IRQn)` for
  pins 0–15 or `GPIO1_Combined_16_31_IRQn` for 16–31 — note RT1062 uses
  combined port interrupts; check the SDK `gpio` example for the exact
  `GPIO_SetPinInterruptConfig` + `GPIO_PortClearInterruptFlags` sequence for
  your SDK version).
- In the ISR: clear the pin flag; if rising edge: `t0 = micros()` (or GPT
  count), `echoActive = true`; if falling edge and `echoActive`: compute
  `pulseUs = micros() - t0`, `distanceMm = (pulseUs * 343u) / 2000u` (speed of
  sound 343 m/s → 0.1715 mm/µs round-trip), clamp to `kNoEcho` if out of range
  or > ~30 ms. Set `distanceMm_`, `ready_ = true`. On timeout (no falling edge
  within ~30–40 ms) set `distanceMm_ = kNoEcho`, `ready_ = true` so the app's
  creep timeout works.
- Trigger period: ~60 ms or slower (echo decay); note the app only uses the
  distance **after** the pattern is detected (the obstacle stopper's slow-down /
  stop logic), so latency is not critical. Telemetry shows `distanceMm` every
  frame; `0xFFFF` = no echo.
- Old reference: `targets/MKV/NXP_hal/NXP_SR04.cpp` uses a 100 kHz PIT plus
  ECHO pin interrupt; the logic maps directly.

### 6.9 `BrushedMotor` and `Servo` (no SDK work, hardware checks)

The truth table in `Motor.cpp` assumes an H-bridge with two PWM inputs
(IN1/IN2) + enable:

| State | IN1 PWM | IN2 PWM | EN |
|---|---|---|---|
| Forward `power>0` | `power` | 0 | 1 |
| Reverse `power<0` | 0 | `-power` | 1 |
| Coast (power 0) | 0 | 0 | 1 |
| Brake | 1 | 1 | 1 |
| Disabled | 0 | 0 | 0 |

Confirm on the new PCB:
- If the driver uses **DIR + EN/PWM** instead of IN1/IN2 PWM, adapt
  `BrushedMotor::apply()` (e.g. forward PWM → DIR pin low/high, EN PWM =
  `|power|`). Keep the `IMotor` interface unchanged.
- PWM frequency 20 kHz (`Board.cpp` constructor): fine for most H-bridges
  (e.g. DRV8871/TB6612/DRV8701-class); verify chips' max PWM frequency and
  shoot-through/dead-time if using complementary outputs. If the bridge has
  built-in dead time, driving IN1/IN2 independently is fine.
- `setEnabled(false)` must guarantee the motor is off (test with wheels off
  the ground). Consider an external pull-down on EN.
- Servo: `Servo::PulseConfig` defaults 1000–2000 µs at 50 Hz (period 20000 µs).
  Confirm the new servo's pulse range and whether it supports 200 Hz (then
  create `Servo` with `PulseConfig{minUs, maxUs, 5000.0f}` and set the PWM
  frequency in `Board.cpp` to 200 Hz). Check the steering direction sign
  (`steeringTrim`, `steeringGain`, `servoDivider` in `Params`).
- Bench test: use the menu/UART commands to set small throttle values with the
  car lifted, verify direction and that `s`/`x` stop the motor.

### 6.10 `Board` and `main` wiring summary

In `Board::init()` (after `BOARD_InitBootPins()` / `BOARD_InitBootClocks()` in
`main`):

1. `clock_.init(SystemCoreClock)` — SysTick 1 ms.
2. `uart_.init()` — LPUART + RX IRQ.
3. `display_.init()` — LPI2C1 + OLED init/flush.
4. `cameraA_.init(); cameraB_.init(); cameraA_.start(); cameraB_.start();`
   — timers, ADCs, GPIO, IRQs.
5. `motor_.init(); servo_.init();` — PWM + GPIO init, servo centered.
6. Buttons init (GPIO inputs; pull-ups configured in `pin_mux.c`).
7. `ultrasonic_.init(); statusLed_.init(); statusLed_.write(false);`

Optional: replace the `Gpio`/`Pwm`/`Uart` constructor `const char*` arguments
in `Board.cpp` with pin enums/descriptors from section 6.2 so the compiler
catches mismatches with `Pins.hpp`.

---

## 7. Interrupt priorities, timing and concurrency

| Source | Priority (suggested) | Work in ISR |
|---|---|---|
| Camera timer ISR (PIT0/PIT1) | 2 | CLK/SI toggles + ADC trigger/read, buffer swap. Must be short and non-blocking. |
| Ultrasonic ECHO edge IRQ | 3 | Timestamp / pulse width compute, set ready flag |
| LPUART RX IRQ | 5 | Read byte, forward to callback (command decode is O(1)) |
| SysTick 1 ms | 15 (lowest) | `millis_++` |

- Main loop (`Car::proc`): menu + camera polling + drive update + telemetry.
  All blocking I/O (OLED refresh ~25 ms, telemetry TX ~0.6 ms, I2C transfers)
  happens in the main loop, never in ISRs. Camera frames continue to be
  captured by ISR during an OLED refresh; the control loop reads the latest
  frame when it resumes.
- Keep camera ISR variables shared with the main loop `volatile`/`std::atomic`
  (`ready_`, double-buffer index). Don't use floating point in ISRs unless
  needed (FPU context saving costs cycles; `LineTracker` etc. run in the main
  loop).
- The `menu` uses a 150 ms debounce per button and reads GPIO directly; no
  interrupts needed for buttons.

---

## 8. Recommended bring-up order

Do these one at a time; keep `nxp_car_sim` as the behavioural reference.

1. **Toolchain + SDK build**: `KITTY_TARGET=rt1062 -DKITTY_LINK_FIRMWARE=ON` builds
   `nxp_car_v2.elf`; flash a minimal image that toggles the status LED in
   `main` (or run `BOARD_InitDebugConsole()` + `printf("boot\n")`).
2. **Clocks**: verify `SystemCoreClock == 600000000` (print or inspect in
   debugger), SysTick increments `clock_.millis()`.
3. **UART telemetry**: `Uart::init()` + `Telemetry::init()`; check that 56-byte
   frames appear at the configured baud (0xAA 0x55 0x02 ...) with a valid
   timestamp. Test commands `+`/`-` change throttle in telemetry `throttle`
   field only after starting (`r`).
4. **OLED + menu**: panel shows `1/21 Target throttle 0.600`; buttons
   PAGE/+/− adjust values; RUN starts the race and clears the display.
5. **Servo**: scope the 50 Hz pulse; verify center, full left/right and sign.
6. **Motor**: wheels off ground; verify forward/reverse/brake/enable and that
   `x` reset + `s` stop cut the motor.
7. **Cameras**: raw frame dump over debug UART; 128 values with a clear dark
   line; then telemetry `positionA/crossingsA/validA` update.
8. **Ultrasonic**: print distance for hand distances; confirm `kNoEcho` when
   nothing is in front; confirm pattern slowdown/stop sequence with a test
   pattern (lower `patternMinCrossings` to 4 for the built-in template or
   record a new template).
9. **Full integration**: run the race (`r`), tune `Params` live via UART
   (`e/f`, `g/h`, `k/l`, `a/b`, `9/0`, `!/@`, `t`) and then via the OLED menu;
   store the final defaults in `Params.hpp`.

---

## 9. Troubleshooting

| Symptom | Likely cause / check |
|---|---|
| ARM build links with `_exit`, `_fstat` undefined | SDK startup/syscalls not linked yet: keep `KITTY_LINK_FIRMWARE=OFF` until section 5 is done, or add `-specs=nano.specs -specs=nosys.specs` and the startup/linker script |
| Nothing boots from flash | Wrong W25Q64 FlexSPI config/LUT, missing boot header, wrong linker script, BOOT_MODE pins not set to internal boot / QSPI, DCD mismatch; test by RAM-download first |
| OLED stays black | I2C address (0x3C vs 0x3D), pull-ups, pin mux for LPI2C1, clock root passed to `LPI2C_MasterInit`, NAK returned by `Lpi2c::write` |
| Telemetry garbage | Wrong UART clock root (`CLOCK_GetClockRootFreq(kCLOCK_UartClkRoot)`), wrong baud, TX/RX swapped, missing level shifter/USB-TTL ground |
| Camera frames all 0 / noisy | ADC channel mismatch, ADC not calibrated, conversion slower than PIT tick (overrun), SI/CLK phase or polarity, exposure/SI pulse width, wrong ADC clock divider |
| Pattern never fires with default template | `patternMinCrossings` default 5 vs built-in template's 4 crossings → set to 4 or record a new template; also check `patternDetectTimeoutMs` blackout after start |
| Motor direction inverted / runs when stopped | H-bridge IN1/IN2 mapping or enable polarity; verify truth table and `EN` pull-down; test with wheels off the ground |
| Servo jitters or hits limits | Wrong PWM frequency/period, pulse range mismatch (`Servo::PulseConfig`), mechanical endpoints vs `steeringTrim`/`servoDivider` |
| Buttons unreliable | Missing internal pull-up on pad config (`pin_mux.c`), floating input, or contact bounce > debounce window |
| `nxp_car_v2.elf` missing after build | `KITTY_LINK_FIRMWARE` is `OFF` by default; set `-DKITTY_LINK_FIRMWARE=ON` once SDK files are in place |

---

## 10. References

- MCUXpresso SDK Builder: <https://mcuxpresso.nxp.com>
- MCUXpresso SDK on GitHub: <https://github.com/nxp-mcuxpresso/mcux-sdk>
  (successor manifest repo: <https://github.com/nxp-mcuxpresso/mcuxsdk-manifests>)
- MCUXpresso Config Tools: <https://www.nxp.com/design/design-center/software/development-software/mcuxpresso-config-tools>
- MIMXRT1060 / MIMXRT1064 Reference Manual and datasheet (NXP, `IMXRT1060RM`,
  `MIMXRT1062` datasheet) — register-level details for FlexPWM, FlexSPI,
  ADC_12b, PIT, GPT.
- W25Q64JV datasheet (Winbond) — JEDEC ID, QE bit, read commands/dummy cycles.
- Old firmware reference (MKV58F1M0VLQ24): `targets/MKV/NXP_hal/NXP_camera.cpp`,
  `NXP_SR04.cpp`, `NXP_PIT.cpp`, `algorithms/camera.cpp`, `algorithms/motor.cpp`.
