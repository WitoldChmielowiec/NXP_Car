#pragma once

#include "kitty/hal/IPwm.hpp"
#include <cstdint>

namespace kitty::rt1062 {

/// One FlexPWM channel. STUB: remembers the duty cycle only.
/// TODO(hw): select FlexPWM submodule/channel, set frequency and duty via
///           PWMx->SM[n].VAL1..VAL5, and enable the output pin mux.
class Pwm final : public IPwm {
public:
    Pwm(const char* channelName, uint16_t frequencyHz);

    void  init() override;
    void  setDutyCycle(float duty01) override;
    void  enable(bool enabled) override;
    float dutyCycle() const override { return duty_; }
    uint16_t frequencyHz() const { return frequencyHz_; }

private:
    const char* channelName_;
    uint16_t    frequencyHz_;
    float       duty_ = 0.0f;
    bool        enabled_ = false;
};

} // namespace kitty::rt1062
