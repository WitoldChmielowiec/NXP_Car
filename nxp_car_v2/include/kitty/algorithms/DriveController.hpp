#pragma once

#include "kitty/Params.hpp"
#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/ObstacleStopper.hpp"

#include <cstdint>

namespace kitty {

/// Turns camera fusion output into motor throttle and servo steering.
///
/// Replaces the old Differential class: the new car has one brushed motor
/// (open-loop, no encoder) and a steering servo, so the electronic differential
/// and encoder PID loops are gone. Only throttle scaling in corners, steering,
/// throttle ramping and the pattern/obstacle stop sequence remain.
class DriveController {
public:
    struct Output {
        float throttle = 0.0f; ///< Motor power [-1..+1].
        float steering = 0.0f; ///< Servo position [-1..+1].
        bool  stopped  = false;///< True when the obstacle stopper reached final stop.
    };

    explicit DriveController(const Params& params);

    void reset(uint32_t nowMs);

    /// One control step. distanceMm may be IUltrasonic::kNoEcho when no sensor is fitted.
    Output update(const FusionOutput& fusion, uint16_t distanceMm, uint32_t nowMs);

    const Output& output() const { return output_; }
    ObstacleStopper& stopper() { return stopper_; }
    const ObstacleStopper& stopper() const { return stopper_; }

private:
    float computeSteering(const FusionOutput& fusion) const;
    float computeTargetThrottle(const FusionOutput& fusion, uint16_t distanceMm, uint32_t nowMs);

    const Params&   params_;
    ObstacleStopper stopper_;
    Output          output_{};
    float           currentThrottle_ = 0.0f;
    uint32_t        lastUpdateMs_    = 0;
};

} // namespace kitty
