#include "kitty/algorithms/LineTracker.hpp"

#include <algorithm>

namespace kitty {

LineTracker::LineTracker(const Params& params, CameraSlot slot)
    : params_(params), slot_(slot) {
    reset();
}

void LineTracker::reset() {
    snapshot_ = Snapshot{};
    snapshot_.leftEdge  = static_cast<uint32_t>(kLineCameraPixels - 1);
    snapshot_.rightEdge = 0;
    filtered_.fill(0);
    centerPixel_       = static_cast<float>(kLineCameraPixels) / 2.0f;
    filteredPosition_  = 0.0f;
    brightnessMean_    = 0;
    hasFiltered_       = false;
    hasPosition_       = false;
}

float LineTracker::process(const LineFrame& raw, uint32_t nowMs) {
    (void)nowMs;

    // 1. Mean brightness of the frame: adaptive threshold between track lines and floor.
    uint32_t brightness = 0;
    for (uint16_t sample : raw) brightness += sample;
    brightness /= static_cast<uint32_t>(kLineCameraPixels);
    snapshot_.brightness = brightness;

    // 2. Long-term brightness EMA (more stable than a single frame).
    if (brightnessMean_ == 0) brightnessMean_ = brightness;
    brightnessMean_ = static_cast<uint32_t>(
        static_cast<float>(brightnessMean_) * (1.0f - params_.brightnessMeanAlpha) +
        static_cast<float>(brightness) * params_.brightnessMeanAlpha);
    snapshot_.brightnessMean = brightnessMean_;

    // 3. Find the inner edge of the dark line on each side of the previous centre.
    //    Scans start at the previous centre +/- search offset and move outward;
    //    the first dark pixel is the track boundary. Previous edges are kept when
    //    no dark pixel is found on a side.
    const float threshold = static_cast<float>(brightness);
    const int   mid       = static_cast<int>(centerPixel_);
    uint32_t    leftEdge  = snapshot_.leftEdge;
    uint32_t    rightEdge = snapshot_.rightEdge;

    for (int i = mid + kSearchOffset + 1; i < static_cast<int>(kLineCameraPixels); ++i) {
        if (raw[static_cast<std::size_t>(i)] < threshold) {
            leftEdge = static_cast<uint32_t>(i);
            break;
        }
    }
    for (int i = mid - kSearchOffset - 1; i >= 0; --i) {
        if (raw[static_cast<std::size_t>(i)] < threshold) {
            rightEdge = static_cast<uint32_t>(i);
            break;
        }
    }
    snapshot_.leftEdge  = leftEdge;
    snapshot_.rightEdge = rightEdge;

    // 4. Midpoint of the two inner edges, expressed relative to the frame centre.
    const float centre = (static_cast<float>(leftEdge) + static_cast<float>(rightEdge)) * 0.5f;
    centerPixel_       = centre;
    snapshot_.position = centre - static_cast<float>(kLineCameraPixels) * 0.5f;
    snapshot_.valid    = true;

    // 5. EMA filter of the position + per-camera mounting offset.
    const std::size_t cam = cameraIndex(slot_);
    const float target    = snapshot_.position + params_.lineOffset[cam];
    if (!hasPosition_) {
        filteredPosition_ = target;
        hasPosition_      = true;
    } else {
        filteredPosition_ = filteredPosition_ * (1.0f - params_.lineFilterAlpha) +
                            target * params_.lineFilterAlpha;
    }
    snapshot_.filteredPosition = filteredPosition_;

    // 6. Per-pixel temporal filter and dark<->bright crossing count.
    applyFrameFilter(raw);
    findCrossings();

    return filteredPosition_;
}

void LineTracker::applyFrameFilter(const LineFrame& raw) {
    const float alpha = params_.frameFilterAlpha;
    if (!hasFiltered_) {
        filtered_    = raw;
        hasFiltered_ = true;
        return;
    }
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        const float value =
            static_cast<float>(filtered_[i]) * (1.0f - alpha) +
            static_cast<float>(raw[i]) * alpha;
        filtered_[i] = static_cast<uint16_t>(value);
    }
}

void LineTracker::findCrossings() {
    uint8_t     crossings = 0;
    const float threshold =
        static_cast<float>(brightnessMean_) * params_.crossingsBrightnessMultiplier;
    const std::size_t cut = params_.crossingsCut;

    if (kLineCameraPixels > 4 + 2 * cut) {
        for (std::size_t i = 1 + cut; i < kLineCameraPixels - 3 - cut; ++i) {
            const bool c0 = filtered_[i - 1] < threshold;
            const bool c1 = filtered_[i] < threshold;
            const bool c2 = filtered_[i + 1] < threshold;
            const bool c3 = filtered_[i + 2] < threshold;

            // Two dark samples followed by two bright samples, or vice versa.
            if ((c0 && c1 && !c2 && !c3) || (!c0 && !c1 && c2 && c3)) {
                ++crossings;
            }
        }
    }
    snapshot_.crossings = crossings;
}

} // namespace kitty
