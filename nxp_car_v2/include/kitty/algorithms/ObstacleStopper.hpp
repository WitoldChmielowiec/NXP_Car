#pragma once

#include "kitty/Params.hpp"

#include <cstdint>

namespace kitty {

/// Two-stage stop sequence: slow down in time, then creep until the obstacle
/// sensor reports the final stop distance (or the creep timeout expires).
///
/// Triggered by a pattern-detection event from the cameras. Works without the
/// ultrasonic sensor too: with no echo it stops after creepTimeoutMs.
class ObstacleStopper {
public:
    enum class Stage : uint8_t {
        Inactive = 0, ///< Normal driving; no stop sequence in progress.
        Slowing  = 1, ///< Pattern seen, slow down for params.slowdownMs.
        Creeping = 2, ///< Creep toward the obstacle until stopDistanceMm.
        Stopped  = 3, ///< Final stop reached; stay still.
    };

    explicit ObstacleStopper(const Params& params);

    void   reset();
    void   trigger(uint32_t nowMs);
    /// Advances the state machine. Call every control cycle.
    Stage  update(uint16_t distanceMm, uint32_t nowMs);

    Stage  stage() const { return stage_; }
    bool   isActive() const { return stage_ == Stage::Slowing || stage_ == Stage::Creeping; }
    bool   isStopped() const { return stage_ == Stage::Stopped; }

private:
    const Params& params_;
    Stage         stage_ = Stage::Inactive;
    uint32_t      triggeredAtMs_ = 0;
    uint32_t      creepingAtMs_  = 0;
};

} // namespace kitty
