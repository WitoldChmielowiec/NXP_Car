#include "kitty/algorithms/DriveController.hpp"

#include <algorithm>
#include <cmath>

namespace kitty {

DriveController::DriveController(const Params& params)
    : params_(params), stopper_(params) {}

void DriveController::reset(uint32_t nowMs) {
    stopper_.reset();
    output_          = Output{};
    currentThrottle_ = 0.0f;
    lastUpdateMs_    = nowMs;
}

float DriveController::computeSteering(const FusionOutput& fusion) const {
    if (!fusion.hasTrack || stopper_.isStopped()) return 0.0f;

    float steering = -(fusion.trackPosition / params_.servoDivider) * params_.steeringGain +
                     params_.steeringTrim;
    return std::clamp(steering, -1.0f, 1.0f);
}

float DriveController::computeTargetThrottle(const FusionOutput& fusion, uint16_t distanceMm,
                                             uint32_t nowMs) {
    // Pattern event starts the two-stage stop sequence.
    if (fusion.patternDetected && params_.patternStopEnabled) {
        stopper_.trigger(nowMs);
    }

    switch (stopper_.update(distanceMm, nowMs)) {
        case ObstacleStopper::Stage::Slowing:
        case ObstacleStopper::Stage::Creeping:
            return params_.creepThrottle;
        case ObstacleStopper::Stage::Stopped:
            return 0.0f;
        case ObstacleStopper::Stage::Inactive:
            break;
    }

    // No camera data -> do not drive blind.
    if (!fusion.hasTrack) return 0.0f;

    // Slow down in corners: the further from the track centre, the lower the throttle.
    const float absPosition = std::fabs(fusion.trackPosition);
    const float cornerFactor =
        std::clamp(1.0f - absPosition * params_.cornerSpeedGain, params_.minCornerFactor, 1.0f);
    return params_.targetThrottle * cornerFactor;
}

DriveController::Output DriveController::update(const FusionOutput& fusion, uint16_t distanceMm,
                                                uint32_t nowMs) {
    const float desired = computeTargetThrottle(fusion, distanceMm, nowMs);

    float dt = 0.0f;
    if (nowMs >= lastUpdateMs_) {
        dt = static_cast<float>(nowMs - lastUpdateMs_) / 1000.0f;
    }
    dt = std::clamp(dt, 0.0f, 0.1f);
    lastUpdateMs_ = nowMs;

    // Ramp the throttle; final stop cuts the motor immediately.
    const float maxStep = params_.throttleRampPerSec * dt;
    if (desired > currentThrottle_) {
        currentThrottle_ = std::min(desired, currentThrottle_ + maxStep);
    } else {
        currentThrottle_ = std::max(desired, currentThrottle_ - maxStep);
    }
    if (stopper_.isStopped()) currentThrottle_ = 0.0f;

    output_.throttle = std::clamp(currentThrottle_, -1.0f, 1.0f);
    output_.steering = computeSteering(fusion);
    output_.stopped  = stopper_.isStopped();
    return output_;
}

} // namespace kitty
