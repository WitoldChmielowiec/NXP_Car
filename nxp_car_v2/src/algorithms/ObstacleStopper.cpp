#include "kitty/algorithms/ObstacleStopper.hpp"

#include "kitty/hal/IUltrasonic.hpp"

namespace kitty {

ObstacleStopper::ObstacleStopper(const Params& params) : params_(params) {}

void ObstacleStopper::reset() {
    stage_         = Stage::Inactive;
    triggeredAtMs_ = 0;
    creepingAtMs_  = 0;
}

void ObstacleStopper::trigger(uint32_t nowMs) {
    if (stage_ == Stage::Inactive) {
        stage_         = Stage::Slowing;
        triggeredAtMs_ = nowMs;
    }
}

ObstacleStopper::Stage ObstacleStopper::update(uint16_t distanceMm, uint32_t nowMs) {
    const bool hasEcho = distanceMm != IUltrasonic::kNoEcho;

    switch (stage_) {
        case Stage::Inactive:
        case Stage::Stopped:
            return stage_;

        case Stage::Slowing:
            if (hasEcho && distanceMm <= params_.stopDistanceMm) {
                stage_ = Stage::Stopped;
            } else if (nowMs - triggeredAtMs_ >= params_.slowdownMs) {
                stage_        = Stage::Creeping;
                creepingAtMs_ = nowMs;
            }
            break;

        case Stage::Creeping:
            if (hasEcho && distanceMm <= params_.stopDistanceMm) {
                stage_ = Stage::Stopped;
            } else if (nowMs - creepingAtMs_ >= params_.creepTimeoutMs) {
                // Hard cap: stop even if the obstacle is out of range or no sensor is fitted.
                stage_ = Stage::Stopped;
            }
            break;
    }
    return stage_;
}

} // namespace kitty
