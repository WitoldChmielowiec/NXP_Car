#include "kitty/algorithms/Pid.hpp"

#include <algorithm>

namespace kitty {

Pid::Pid(float kp, float ki, float kd, float outputLimit)
    : kp_(kp), ki_(ki), kd_(kd), outputLimit_(outputLimit) {}

float Pid::calculate(float setpoint, float current) {
    const float error = setpoint - current;

    // Integral with anti-windup: never larger than the output limit.
    integral_ += ki_ * error;
    integral_ = std::clamp(integral_, -outputLimit_, outputLimit_);

    // Derivative on measurement: no kick when the setpoint changes.
    float derivative = 0.0f;
    if (hasPrevious_) {
        derivative = -kd_ * (current - previousMeasurement_);
    }
    previousMeasurement_ = current;
    hasPrevious_ = true;

    const float output = kp_ * error + integral_ + derivative;
    return std::clamp(output, -outputLimit_, outputLimit_);
}

void Pid::reset() {
    integral_ = 0.0f;
    previousMeasurement_ = 0.0f;
    hasPrevious_ = false;
}

} // namespace kitty
