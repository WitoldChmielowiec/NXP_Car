#pragma once

#include "kitty/Types.hpp"
#include "kitty/hal/IClock.hpp"
#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/IGpio.hpp"
#include "kitty/hal/ILineCamera.hpp"
#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IServo.hpp"
#include "kitty/hal/IUltrasonic.hpp"
#include "kitty/hal/IUart.hpp"

#include "kitty/platform/rt1062/Gpio.hpp"
#include "kitty/platform/rt1062/LineScanCamera.hpp"
#include "kitty/platform/rt1062/Motor.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"
#include "kitty/platform/rt1062/Pwm.hpp"
#include "kitty/platform/rt1062/Servo.hpp"
#include "kitty/platform/rt1062/SystemClock.hpp"
#include "kitty/platform/rt1062/Uart.hpp"
#include "kitty/platform/rt1062/Ultrasonic.hpp"

namespace kitty::rt1062 {

/// Owns every physical peripheral of the new car and exposes it through the
/// abstract HAL interfaces. This is the only place where Pins.hpp is consumed.
///
/// Board is passed to kitty::Car by dependency injection (see main.cpp), so the
/// application layer never includes a chip-specific header.
class Board {
public:
    Board();
    void init();

    IClock&      clock()      { return clock_; }
    IUart&       uart()       { return uart_; }
    IDisplay&    display()    { return display_; }
    ILineCamera& camera(CameraSlot slot);
    IMotor&      motor()      { return motor_; }
    IServo&      servo()      { return servo_; }
    IUltrasonic& ultrasonic() { return ultrasonic_; }
    IGpio&       button(ButtonId id);
    IGpio&       statusLed()  { return statusLed_; }

private:
    SystemClock       clock_;
    Uart              uart_;
    OledI2c           display_;

    LineScanCamera    cameraA_;
    LineScanCamera    cameraB_;

    Pwm               motorForwardPwm_;
    Pwm               motorBackwardPwm_;
    Gpio              motorEnable_;
    BrushedMotor      motor_;

    Pwm               servoPwm_;
    Servo             servo_;

    Gpio              buttonPage_;
    Gpio              buttonPlus_;
    Gpio              buttonMinus_;
    Gpio              buttonRun_;

    Gpio              ultrasonicTrigger_;
    Gpio              ultrasonicEcho_;
    Ultrasonic        ultrasonic_;

    Gpio              statusLed_;

    bool initialized_ = false;
};

} // namespace kitty::rt1062
