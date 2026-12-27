#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"

namespace kitty {

/// Extracts the track position from one 128-pixel frame of a single line camera.
///
/// Ported from the old Algorithm::calculatePosition(), without the encoder and
/// Differential dependencies. One instance is kept per camera so both cameras
/// maintain their own EMA filters and edge history.
class LineTracker {
public:
    struct Snapshot {
        float    position         = 0.0f; ///< Raw offset from frame centre, range about [-64, +64].
        float    filteredPosition = 0.0f; ///< EMA-filtered position + mounting offset; used for steering.
        uint32_t brightness       = 0;    ///< Mean brightness of the last frame.
        uint32_t brightnessMean   = 0;    ///< Long-term EMA of brightness (adaptive threshold).
        uint32_t leftEdge         = 0;    ///< Edge index found by scanning from high indices toward the centre.
        uint32_t rightEdge        = 0;    ///< Edge index found by scanning from low indices toward the centre.
        uint8_t  crossings        = 0;    ///< Stable dark<->bright crossings in the filtered frame.
        bool     valid            = false;///< True after at least one frame was processed.
    };

    LineTracker(const Params& params, CameraSlot slot);

    /// Processes one raw frame and returns the filtered track position.
    float process(const LineFrame& raw, uint32_t nowMs);

    /// Clears filters and edge history (call before a new run).
    void reset();

    const Snapshot& snapshot() const { return snapshot_; }
    /// Time-filtered frame used for crossing/pattern detection.
    const LineFrame& filteredFrame() const { return filtered_; }

private:
    static constexpr int kSearchOffset = 10;

    void applyFrameFilter(const LineFrame& raw);
    void findCrossings();

    const Params&  params_;
    CameraSlot     slot_;
    Snapshot       snapshot_{};
    LineFrame      filtered_{};
    float          centerPixel_      = static_cast<float>(kLineCameraPixels) / 2.0f;
    float          filteredPosition_ = 0.0f;
    uint32_t       brightnessMean_   = 0;
    bool           hasFiltered_      = false;
    bool           hasPosition_      = false;
};

} // namespace kitty
