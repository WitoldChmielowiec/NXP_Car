#include "kitty/platform/rt1062/Servo.hpp"

#include <algorithm>

namespace kitty::rt1062 {

Servo::Servo(IPwm& pwm, PulseConfig config) : pwm_(pwm), config_(config) {}

void Servo::init() {
    pwm_.init();
    pwm_.enable(true);
    center();
}

void Servo::setPosition(float normalized) {
    position_ = std::clamp(normalized, -1.0f, 1.0f);

    const float centerPulse = (config_.minPulseUs + config_.maxPulseUs) * 0.5f;
    const float halfRange   = (config_.maxPulseUs - config_.minPulseUs) * 0.5f;
    const float pulseUs     = centerPulse + position_ * halfRange;
    pwm_.setDutyCycle(pulseUs / config_.periodUs);
}

void Servo::center() {
    setPosition(0.0f);
}

void Servo::disable() {
    pwm_.setDutyCycle(0.0f);
    pwm_.enable(false);
}

} // namespace kitty::rt1062
