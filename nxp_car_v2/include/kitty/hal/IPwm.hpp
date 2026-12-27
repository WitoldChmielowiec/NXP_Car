#pragma once

namespace kitty {

/// One PWM output channel (FlexPWM channel on RT1062).
class IPwm {
public:
    virtual ~IPwm() = default;

    virtual void init() = 0;
    /// Duty cycle in range [0.0, 1.0].
    virtual void setDutyCycle(float duty01) = 0;
    virtual void enable(bool enabled) = 0;
    virtual float dutyCycle() const = 0;
};

} // namespace kitty
