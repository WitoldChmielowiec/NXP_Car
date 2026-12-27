#include "kitty/algorithms/PatternDetector.hpp"

#include <cmath>

namespace kitty {

namespace {

/// Correlation is only accepted when both signals are well above a flat line.
constexpr float kMinNorm = 1e-3f;

/// Default 128-pixel template recorded with the old horizontal camera.
/// TODO(tune): re-record for the new camera mounts (horizontal and vertical
/// may need separate templates).
constexpr std::array<float, kLineCameraPixels> kDefaultPattern = {
    7,   8,   13,  11,  18,  19,  28,  32,  36,  37,  41,  39,  34,  30,  40,  55,  71,  75,  78,  79,  81,  80,
    84,  84,  89,  86,  88,  89,  89,  83,  68,  48,  36,  37,  37,  37,  38,  37,  40,  40,  41,  44,  44,  45,
    48,  47,  52,  51,  62,  78,  97,  105, 108, 105, 107, 107, 110, 108, 109, 108, 106, 111, 112, 108, 111, 100,
    91,  79,  78,  75,  79,  77,  80,  77,  79,  79,  82,  79,  83,  82,  84,  80,  82,  81,  84,  86,  98,  105,
    110, 105, 107, 104, 108, 105, 106, 103, 103, 100, 100, 96,  96,  93,  92,  80,  59,  40,  41,  50,  60,  58,
    58,  52,  52,  47,  44,  38,  37,  26,  20,  16,  14,  9,   10,  6,   8,   4,   0,   0};

} // namespace

const std::array<float, kLineCameraPixels>& PatternDetector::defaultTemplate() {
    return kDefaultPattern;
}

PatternDetector::PatternDetector() : PatternDetector(Template(kDefaultPattern)) {}

PatternDetector::PatternDetector(Template pattern) {
    float mean = 0.0f;
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        pattern_[i] = pattern[i];
        mean += pattern_[i];
    }
    mean /= static_cast<float>(kLineCameraPixels);

    float norm = 0.0f;
    for (float value : pattern_) {
        const float delta = value - mean;
        norm += delta * delta;
    }

    patternMean_ = mean;
    patternNorm_ = std::sqrt(norm);
}

void PatternDetector::reset(uint32_t nowMs) {
    started_          = true;
    startedAtMs_      = nowMs;
    active_           = false;
    lastCorrelation_  = 0.0f;
}

bool PatternDetector::update(const LineFrame& filtered, uint8_t crossings, uint32_t nowMs,
                             const Params& params) {
    if (!started_) {
        started_     = true;
        startedAtMs_ = nowMs;
    }

    // Blackout after the start of the run: avoid false stops on the start line.
    if (nowMs - startedAtMs_ < params.patternDetectTimeoutMs) {
        active_          = false;
        lastCorrelation_ = 0.0f;
        return false;
    }

    const float corr = correlation(filtered);
    lastCorrelation_ = corr;

    const bool match = patternNorm_ > kMinNorm &&
                       corr > params.patternCorrelationThreshold &&
                       crossings >= params.patternMinCrossings;

    // Edge-triggered: one event when the pattern appears, none while it stays.
    const bool event = match && !active_;
    active_          = match;
    return event;
}

float PatternDetector::correlation(const LineFrame& filtered) const {
    // 3-point smoothing [1, 5, 1] / 7 to suppress single-pixel noise.
    std::array<float, kLineCameraPixels> smoothed{};
    smoothed[0] = static_cast<float>(filtered[0]);
    smoothed[kLineCameraPixels - 1] = static_cast<float>(filtered[kLineCameraPixels - 1]);
    for (std::size_t i = 1; i < kLineCameraPixels - 1; ++i) {
        smoothed[i] = (static_cast<float>(filtered[i - 1]) + 5.0f * static_cast<float>(filtered[i]) +
                       static_cast<float>(filtered[i + 1])) /
                      7.0f;
    }

    float mean = 0.0f;
    for (float value : smoothed) mean += value;
    mean /= static_cast<float>(kLineCameraPixels);

    float norm = 0.0f;
    for (float value : smoothed) {
        const float delta = value - mean;
        norm += delta * delta;
    }
    norm = std::sqrt(norm);
    if (norm < kMinNorm || patternNorm_ < kMinNorm) return 0.0f;

    // Normalized Pearson correlation in [-1, +1].
    float dot = 0.0f;
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        dot += (smoothed[i] - mean) * (pattern_[i] - patternMean_);
    }
    return dot / (norm * patternNorm_);
}

} // namespace kitty
