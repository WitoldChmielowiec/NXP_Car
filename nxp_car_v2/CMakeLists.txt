cmake_minimum_required(VERSION 3.24)
project(nxp_car_v2 LANGUAGES CXX)

# ------------------------------------------------------------------------------
# NXP_Car v2 — MIMXRT1062DVJ6B firmware backbone
#
# Two build targets:
#   host   — compiles every layer against the stub platform implementation
#            (g++/MSVC/clang, no SDK needed). Used for smoke builds and host tests.
#   rt1062 — cross-compiled firmware skeleton using cmake/arm-none-eabi.cmake.
#            TODO(hw): add the MCUXpresso SDK (startup, linker script, drivers)
#            and replace the stub platform sources with SDK-backed ones.
# ------------------------------------------------------------------------------
set(KITTY_TARGET "host" CACHE STRING "Build target: host or rt1062")
set_property(CACHE KITTY_TARGET PROPERTY STRINGS host rt1062)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Portable application layer (no MCU-specific code).
set(KITTY_CORE_SOURCES
    src/algorithms/Pid.cpp
    src/algorithms/LineTracker.cpp
    src/algorithms/PatternDetector.cpp
    src/algorithms/CameraFusion.cpp
    src/algorithms/ObstacleStopper.cpp
    src/algorithms/DriveController.cpp
    src/app/Menu.cpp
    src/app/Telemetry.cpp
    src/app/Car.cpp
)

# RT1062 platform layer. Currently all stubs; see include/kitty/platform/rt1062/*.hpp
set(KITTY_PLATFORM_SOURCES
    src/platform/rt1062/SystemClock.cpp
    src/platform/rt1062/Gpio.cpp
    src/platform/rt1062/Pwm.cpp
    src/platform/rt1062/Uart.cpp
    src/platform/rt1062/Motor.cpp
    src/platform/rt1062/Servo.cpp
    src/platform/rt1062/OledI2c.cpp
    src/platform/rt1062/LineScanCamera.cpp
    src/platform/rt1062/Ultrasonic.cpp
    src/platform/rt1062/Board.cpp
)

add_library(kitty_core STATIC ${KITTY_CORE_SOURCES})
target_include_directories(kitty_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(kitty_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>)

add_library(kitty_platform STATIC ${KITTY_PLATFORM_SOURCES})
target_link_libraries(kitty_platform PUBLIC kitty_core)
target_compile_options(kitty_platform PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>)

add_executable(nxp_car_v2 src/main.cpp)
target_link_libraries(nxp_car_v2 PRIVATE kitty_platform)
target_compile_options(nxp_car_v2 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>)

if(KITTY_TARGET STREQUAL "rt1062")
    # Cross-compilation settings for the MIMXRT1062DVJ6B (Cortex-M7 @ 600 MHz, FPU).
    # TODO(hw): MCUXpresso SDK, startup file, linker script (external W25Q64 flash /
    #           RAM layout), and real driver implementations are not part of this repo yet.
    target_compile_options(kitty_core PRIVATE
        -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -fno-exceptions -fno-rtti)
    target_compile_options(kitty_platform PRIVATE
        -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -fno-exceptions -fno-rtti)
    target_compile_options(nxp_car_v2 PRIVATE
        -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -fno-exceptions -fno-rtti)
    target_link_options(nxp_car_v2 PRIVATE
        -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -nostartfiles)
    set_target_properties(nxp_car_v2 PROPERTIES SUFFIX ".elf")
endif()
