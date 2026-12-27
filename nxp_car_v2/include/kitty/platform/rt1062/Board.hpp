#pragma once

#include "kitty/Types.hpp"
#include "kitty/hal/IBoard.hpp"

#include "kitty/platform/rt1062/Gpio.hpp"
#include "kitty/platform/rt1062/LineScanCamera.hpp"
#include "kitty/platform/rt1062/Lpi2c.hpp"
#include "kitty/platform/rt1062/Motor.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"
#include "kitty/platform/rt1062/Pwm.hpp"
#include "kitty/platform/rt1062/Servo.hpp"
#include "kitty/platform/rt1062/SystemClock.hpp"
#include "kitty/platform/rt1062/Uart.hpp"
#include "kitty/platform/rt1062/Ultrasonic.hpp"

namespace kitty::rt1062 {

/// Owns every peripheral of the new car and exposes it through IBoard.
/// This is the only place where Pins.hpp is consumed.
class Board final : public IBoard {
public:
    Board();

    void init() override;

    IClock&      clock() override { return clock_; }
    IUart&       uart() override { return uart_; }
    IDisplay&    display() override { return display_; }
    ILineCamera& camera(CameraSlot slot) override;
    IMotor&      motor() override { return motor_; }
    IServo&      servo() override { return servo_; }
    IUltrasonic& ultrasonic() override { return ultrasonic_; }
    IGpio&       button(ButtonId id) override;
    IGpio&       statusLed() override { return statusLed_; }

private:
    SystemClock    clock_;
    Uart           uart_;
    Lpi2c          i2c_;
    OledI2c        display_;

    LineScanCamera cameraA_;
    LineScanCamera cameraB_;

    Pwm            motorForwardPwm_;
    Pwm            motorBackwardPwm_;
    Gpio           motorEnable_;
    BrushedMotor   motor_;

    Pwm            servoPwm_;
    Servo          servo_;

    Gpio           buttonPage_;
    Gpio           buttonPlus_;
    Gpio           buttonMinus_;
    Gpio           buttonRun_;

    Gpio           ultrasonicTrigger_;
    Gpio           ultrasonicEcho_;
    Ultrasonic     ultrasonic_;

    Gpio           statusLed_;

    bool initialized_ = false;
};

} // namespace kitty::rt1062
