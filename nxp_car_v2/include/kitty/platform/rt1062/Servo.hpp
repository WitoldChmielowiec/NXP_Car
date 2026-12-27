#pragma once

#include "kitty/hal/IPwm.hpp"
#include "kitty/hal/IServo.hpp"

namespace kitty::rt1062 {

/// RC steering servo driven by one PWM channel (typically 50 Hz).
/// STUB: converts normalized position to duty cycle; PWM output is a stub.
class Servo final : public IServo {
public:
    struct PulseConfig {
        float minPulseUs; ///< Pulse width at normalized position -1.0.
        float maxPulseUs; ///< Pulse width at normalized position +1.0.
        float periodUs;   ///< PWM period (50 Hz default). TODO(hw): new servo may be 200 Hz.

        constexpr PulseConfig(float minUs = 1000.0f, float maxUs = 2000.0f,
                              float period = 20000.0f)
            : minPulseUs(minUs), maxPulseUs(maxUs), periodUs(period) {}
    };

    Servo(IPwm& pwm, PulseConfig config = {});

    void  init() override;
    void  setPosition(float normalized) override;
    void  center() override;
    void  disable() override;
    float position() const override { return position_; }

private:
    IPwm&       pwm_;
    PulseConfig config_;
    float       position_ = 0.0f;
};

} // namespace kitty::rt1062
