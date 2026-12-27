#include "kitty/platform/rt1062/Pwm.hpp"

#include <algorithm>

namespace kitty::rt1062 {

Pwm::Pwm(const char* channelName, uint16_t frequencyHz)
    : channelName_(channelName), frequencyHz_(frequencyHz) {}

void Pwm::init() {
    // TODO(hw): configure FlexPWM submodule/clock, period from frequencyHz_,
    //           and route the channel to the pad in IOMUXC.
}

void Pwm::setDutyCycle(float duty01) {
    duty_ = std::clamp(duty01, 0.0f, 1.0f);
    // TODO(hw): write duty to the FlexPWM VAL registers when enabled_.
}

void Pwm::enable(bool enabled) {
    enabled_ = enabled;
    // TODO(hw): set/clear FlexPWM MASK bits for this channel.
}

} // namespace kitty::rt1062
