cmake_minimum_required(VERSION 3.24)
project(nxp_car_v2 LANGUAGES CXX)

# ------------------------------------------------------------------------------
# NXP_Car v2 - MIMXRT1062DVJ6B firmware
#
# Two build targets:
#   host   - compiles every layer against the stub platform implementation and
#            the host simulator (g++/MSVC/clang, no SDK needed). Used for the
#            automated test-suite and the simulated demo.
#   rt1062 - cross-compiled firmware using cmake/arm-none-eabi.cmake.
#            By default only the static libraries / object files are compiled
#            (verified with arm-none-eabi-gcc). Set -DKITTY_LINK_FIRMWARE=ON
#            after adding the MCUXpresso SDK (startup, vector table, linker
#            script, fsl drivers) as described in docs/DRIVERS.md.
# ------------------------------------------------------------------------------
set(KITTY_TARGET "host" CACHE STRING "Build target: host or rt1062")
set_property(CACHE KITTY_TARGET PROPERTY STRINGS host rt1062)
option(KITTY_LINK_FIRMWARE "rt1062: link nxp_car_v2.elf (requires MCUXpresso SDK)" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(KITTY_WARNINGS
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>)

set(KITTY_CORTEX_M7_FLAGS
    -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard)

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

# RT1062 platform layer. The drivers without MCU access are complete; the
# peripheral-register drivers are stubs with TODO(hw) markers (docs/DRIVERS.md).
set(KITTY_PLATFORM_SOURCES
    src/platform/rt1062/SystemClock.cpp
    src/platform/rt1062/Gpio.cpp
    src/platform/rt1062/Pwm.cpp
    src/platform/rt1062/Uart.cpp
    src/platform/rt1062/Lpi2c.cpp
    src/platform/rt1062/Motor.cpp
    src/platform/rt1062/Servo.cpp
    src/platform/rt1062/OledI2c.cpp
    src/platform/rt1062/LineScanCamera.cpp
    src/platform/rt1062/Ultrasonic.cpp
    src/platform/rt1062/Board.cpp
)

add_library(kitty_core STATIC ${KITTY_CORE_SOURCES})
target_include_directories(kitty_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(kitty_core PRIVATE ${KITTY_WARNINGS})

add_library(kitty_platform STATIC ${KITTY_PLATFORM_SOURCES})
target_link_libraries(kitty_platform PUBLIC kitty_core)
target_compile_options(kitty_platform PRIVATE ${KITTY_WARNINGS})

if(KITTY_TARGET STREQUAL "host")
    # Host simulator (implements IBoard on top of fake peripherals).
    add_library(kitty_sim STATIC src/platform/sim/SimBoard.cpp)
    target_link_libraries(kitty_sim PUBLIC kitty_platform)
    target_compile_options(kitty_sim PRIVATE ${KITTY_WARNINGS})

    # Firmware entry point, compiled on the host only as a smoke build.
    # (Running it on the host spins forever; use nxp_car_sim instead.)
    add_executable(nxp_car_v2 src/main.cpp)
    target_link_libraries(nxp_car_v2 PRIVATE kitty_platform)
    target_compile_options(nxp_car_v2 PRIVATE ${KITTY_WARNINGS})

    # Host simulator demo: drives a virtual car over a generated track and prints
    # the control loop / telemetry statistics (no hardware required).
    add_executable(nxp_car_sim sim/sim_main.cpp)
    target_link_libraries(nxp_car_sim PRIVATE kitty_sim)
    target_compile_options(nxp_car_sim PRIVATE ${KITTY_WARNINGS})

    enable_testing()
    add_executable(kitty_tests
        tests/main.cpp
        tests/AlgoTests.cpp
        tests/PlatformTests.cpp
        tests/AppTests.cpp
    )
    target_link_libraries(kitty_tests PRIVATE kitty_sim)
    target_compile_options(kitty_tests PRIVATE ${KITTY_WARNINGS})
    add_test(NAME kitty_tests COMMAND kitty_tests)
elseif(KITTY_TARGET STREQUAL "rt1062")
    foreach(tgt kitty_core kitty_platform)
        target_compile_options(${tgt} PRIVATE ${KITTY_CORTEX_M7_FLAGS} -fno-exceptions -fno-rtti)
    endforeach()

    if(KITTY_LINK_FIRMWARE)
        # TODO(hw): link the MCUXpresso SDK startup file, vector table, board
        # files and a linker script for the external W25Q64 flash once the SDK
        # is added; see docs/DRIVERS.md for the exact CMake changes.
        add_executable(nxp_car_v2 src/main.cpp)
        target_link_libraries(nxp_car_v2 PRIVATE kitty_platform)
        target_compile_options(nxp_car_v2 PRIVATE ${KITTY_WARNINGS}
            ${KITTY_CORTEX_M7_FLAGS} -fno-exceptions -fno-rtti)
        target_link_options(nxp_car_v2 PRIVATE ${KITTY_CORTEX_M7_FLAGS}
            -nostartfiles -specs=nano.specs -specs=nosys.specs)
        set_target_properties(nxp_car_v2 PROPERTIES SUFFIX ".elf")
    else()
        # Compile the firmware entry point as an object file with the ARM
        # toolchain; linking stays disabled until the SDK is integrated.
        add_library(nxp_car_v2_object OBJECT src/main.cpp)
        target_link_libraries(nxp_car_v2_object PRIVATE kitty_platform)
        target_compile_options(nxp_car_v2_object PRIVATE ${KITTY_WARNINGS}
            ${KITTY_CORTEX_M7_FLAGS} -fno-exceptions -fno-rtti)
    endif()
else()
    message(FATAL_ERROR "KITTY_TARGET must be 'host' or 'rt1062' (got '${KITTY_TARGET}')")
endif()
