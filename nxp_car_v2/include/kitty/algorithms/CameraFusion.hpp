#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"
#include "kitty/algorithms/LineTracker.hpp"
#include "kitty/algorithms/PatternDetector.hpp"

namespace kitty {

/// Combined result delivered from the camera layer to the drive controller.
struct FusionOutput {
    bool     hasTrack         = false; ///< At least one enabled camera has produced a valid frame.
    float    trackPosition    = 0.0f;  ///< Steering position from the preferred (horizontal) camera.
    float    rawPosition      = 0.0f;  ///< Unfiltered position of the preferred camera.
    uint8_t  crossings        = 0;     ///< Crossings reported by the preferred camera.
    float    correlation      = 0.0f;  ///< Pattern correlation of the preferred camera.
    bool     patternDetected  = false; ///< True on the cycle a pattern event was reported.
    bool     horizontalFresh  = false;
    bool     verticalFresh    = false;
};

/// Owns both camera channels and combines them into one FusionOutput.
///
/// The camera roles (Horizontal / Vertical / Unknown) come from Params, so the
/// wiring can be swapped without code changes. Steering uses the Horizontal
/// camera when available (falling back to the other enabled camera); pattern
/// detection runs on every enabled camera.
class CameraFusion {
public:
    explicit CameraFusion(const Params& params);

    void reset(uint32_t nowMs);

    /// Feeds a new frame for the given slot. Frames for disabled cameras are ignored.
    void submit(CameraSlot slot, const LineFrame& raw, uint32_t nowMs);

    /// Returns the latest fused result and clears the one-shot fresh/pattern flags.
    FusionOutput takeOutput();

    /// Last processed snapshot of a camera (for telemetry / debugging).
    const LineTracker::Snapshot& snapshot(CameraSlot slot) const;
    /// Last pattern correlation of a camera.
    float correlation(CameraSlot slot) const;

private:
    struct Channel {
        LineTracker      tracker;
        PatternDetector  detector;
        bool             fresh        = false;
        bool             freshPattern = false;

        Channel(const Params& params, CameraSlot slot) : tracker(params, slot) {}
    };

    Channel& channel(CameraSlot slot);
    const Channel& channel(CameraSlot slot) const;
    void refreshOutput();

    const Params& params_;
    Channel       channelA_;
    Channel       channelB_;
    FusionOutput  output_{};
};

} // namespace kitty
