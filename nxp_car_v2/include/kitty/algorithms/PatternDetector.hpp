#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"

#include <array>
#include <span>

namespace kitty {

/// Detects a special track pattern (stop zone / finish marker) by normalized
/// Pearson correlation against a 128-element template.
///
/// One instance per camera: the horizontal and vertical cameras may need
/// different templates once their mounting is confirmed.
class PatternDetector {
public:
    using Template = std::span<const float, kLineCameraPixels>;

    /// Uses the built-in default template (recorded with the old horizontal camera).
    PatternDetector();
    explicit PatternDetector(Template pattern);

    /// The built-in default template (128 samples).
    static const std::array<float, kLineCameraPixels>& defaultTemplate();

    /// Restarts detection and the post-start blackout timer at nowMs.
    void reset(uint32_t nowMs);

    /// Feeds one time-filtered frame. Returns true once per pattern event
    /// (edge-triggered: rises when correlation and crossing criteria are met).
    bool update(const LineFrame& filtered, uint8_t crossings, uint32_t nowMs, const Params& params);

    float lastCorrelation() const { return lastCorrelation_; }
    bool  isActive() const { return active_; }

private:
    float correlation(const LineFrame& filtered) const;

    std::array<float, kLineCameraPixels> pattern_{};
    float    patternMean_ = 0.0f;
    float    patternNorm_ = 0.0f;
    float    lastCorrelation_ = 0.0f;
    uint32_t startedAtMs_ = 0;
    bool     started_ = false;
    bool     active_ = false;
};

} // namespace kitty
