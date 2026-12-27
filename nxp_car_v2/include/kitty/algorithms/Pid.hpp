#pragma once

namespace kitty {

/// Discrete PID controller with output saturation and anti-windup.
///
/// Carried over from the old car, cleaned up:
///  - derivative acts on the measurement (no setpoint kick),
///  - integral is clamped to the output limit,
///  - calculate(setpoint, current) is iteration-based (no explicit dt).
class Pid {
public:
    Pid(float kp = 0.0f, float ki = 0.0f, float kd = 0.0f, float outputLimit = 1.0f);

    /// One control step. Returns the output clamped to [-outputLimit, +outputLimit].
    float calculate(float setpoint, float current);
    void  reset();

    void  setKp(float kp) { kp_ = kp; }
    void  setKi(float ki) { ki_ = ki; }
    void  setKd(float kd) { kd_ = kd; }
    void  setOutputLimit(float limit) { outputLimit_ = limit; }

    float kp() const { return kp_; }
    float ki() const { return ki_; }
    float kd() const { return kd_; }
    float outputLimit() const { return outputLimit_; }

private:
    float kp_;
    float ki_;
    float kd_;
    float outputLimit_;
    float integral_ = 0.0f;
    float previousMeasurement_ = 0.0f;
    bool  hasPrevious_ = false;
};

} // namespace kitty
