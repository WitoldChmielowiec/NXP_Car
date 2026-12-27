#include "kitty/platform/rt1062/Board.hpp"
#include "kitty/platform/rt1062/Pins.hpp"

namespace kitty::rt1062 {

Board::Board()
    : clock_(),
      uart_(pins::kUartTelemetry, 921600),
      i2c_(pins::kOledScl, pins::kOledSda, 400000),
      display_(i2c_),
      cameraA_(pins::kCamA_Clk, pins::kCamA_Si, 0),
      cameraB_(pins::kCamB_Clk, pins::kCamB_Si, 1),
      motorForwardPwm_(pins::kMotorForwardPwm, 20000),
      motorBackwardPwm_(pins::kMotorBackwardPwm, 20000),
      motorEnable_(pins::kMotorEnablePin, true, false),
      motor_(motorForwardPwm_, motorBackwardPwm_, motorEnable_),
      servoPwm_(pins::kServoPwm, 50),
      servo_(servoPwm_),
      buttonPage_(pins::kButtonPage, false, true),
      buttonPlus_(pins::kButtonPlus, false, true),
      buttonMinus_(pins::kButtonMinus, false, true),
      buttonRun_(pins::kButtonRun, false, true),
      ultrasonicTrigger_(pins::kUltrasonicTrigger, true, false),
      ultrasonicEcho_(pins::kUltrasonicEcho, false, false),
      ultrasonic_(pins::kUltrasonicTrigger, pins::kUltrasonicEcho),
      statusLed_(pins::kStatusLed, true, false) {}

void Board::init() {
    if (initialized_) return;

    // Clock/SysTick: TODO(hw) enable SysTick 1 ms in startup code (docs/DRIVERS.md).
    uart_.init();
    display_.init();

    cameraA_.init();
    cameraB_.init();
    cameraA_.start();
    cameraB_.start();

    motor_.init();
    servo_.init();

    buttonPage_.init();
    buttonPlus_.init();
    buttonMinus_.init();
    buttonRun_.init();

    ultrasonic_.init();
    statusLed_.init();
    statusLed_.write(false);

    initialized_ = true;
}

ILineCamera& Board::camera(CameraSlot slot) {
    return slot == CameraSlot::A ? cameraA_ : cameraB_;
}

IGpio& Board::button(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

} // namespace kitty::rt1062
