#include "kitty/platform/rt1062/Motor.hpp"

#include <algorithm>

namespace kitty::rt1062 {

BrushedMotor::BrushedMotor(IPwm& forwardPwm, IPwm& backwardPwm, IGpio& enablePin)
    : forwardPwm_(forwardPwm), backwardPwm_(backwardPwm), enablePin_(enablePin) {}

void BrushedMotor::init() {
    forwardPwm_.init();
    backwardPwm_.init();
    enablePin_.init();
    forwardPwm_.setDutyCycle(0.0f);
    backwardPwm_.setDutyCycle(0.0f);
    enablePin_.write(false);
    enabled_ = false;
}

void BrushedMotor::setPower(float power) {
    power_   = std::clamp(power, -1.0f, 1.0f);
    braking_ = false;
    apply();
}

void BrushedMotor::brake() {
    power_   = 0.0f;
    braking_ = true;
    apply();
}

void BrushedMotor::setEnabled(bool enabled) {
    enabled_ = enabled;
    enablePin_.write(enabled);
    if (!enabled_) {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(0.0f);
    } else {
        apply();
    }
}

void BrushedMotor::apply() {
    if (!enabled_) {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(0.0f);
        return;
    }
    if (braking_) {
        // TODO(hw): confirm the H-bridge brake state (both inputs high vs. coast).
        forwardPwm_.setDutyCycle(1.0f);
        backwardPwm_.setDutyCycle(1.0f);
        return;
    }
    if (power_ >= 0.0f) {
        forwardPwm_.setDutyCycle(power_);
        backwardPwm_.setDutyCycle(0.0f);
    } else {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(-power_);
    }
}

} // namespace kitty::rt1062
