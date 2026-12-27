#pragma once

#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IPwm.hpp"
#include "kitty/hal/IGpio.hpp"

namespace kitty::rt1062 {

/// Single brushed motor behind an H-bridge (two PWM inputs + enable).
/// STUB: computes the PWM duties; the PWM/GPIO drivers are themselves stubs.
/// TODO(hw): confirm H-bridge truth table on the new PCB (IN1/IN2 PWM vs DIR+EN).
class BrushedMotor final : public IMotor {
public:
    BrushedMotor(IPwm& forwardPwm, IPwm& backwardPwm, IGpio& enablePin);

    void  init() override;
    void  setPower(float power) override;
    void  brake() override;
    void  setEnabled(bool enabled) override;
    float power() const override { return power_; }
    bool  enabled() const override { return enabled_; }

private:
    void apply();

    IPwm& forwardPwm_;
    IPwm& backwardPwm_;
    IGpio& enablePin_;
    float  power_      = 0.0f;
    bool   enabled_    = false;
    bool   braking_    = false;
};

} // namespace kitty::rt1062
