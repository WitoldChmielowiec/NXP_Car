#include "kitty/algorithms/CameraFusion.hpp"

namespace kitty {

CameraFusion::CameraFusion(const Params& params)
    : params_(params),
      channelA_(params, CameraSlot::A),
      channelB_(params, CameraSlot::B) {}

CameraFusion::Channel& CameraFusion::channel(CameraSlot slot) {
    return slot == CameraSlot::A ? channelA_ : channelB_;
}

const CameraFusion::Channel& CameraFusion::channel(CameraSlot slot) const {
    return slot == CameraSlot::A ? channelA_ : channelB_;
}

void CameraFusion::reset(uint32_t nowMs) {
    for (Channel* ch : {&channelA_, &channelB_}) {
        ch->tracker.reset();
        ch->detector.reset(nowMs);
        ch->fresh        = false;
        ch->freshPattern = false;
    }
    output_ = FusionOutput{};
}

void CameraFusion::submit(CameraSlot slot, const LineFrame& raw, uint32_t nowMs) {
    const std::size_t idx = cameraIndex(slot);
    if (!params_.cameraEnabled[idx]) return;

    Channel& ch = channel(slot);
    ch.tracker.process(raw, nowMs);
    const bool event = ch.detector.update(ch.tracker.filteredFrame(),
                                          ch.tracker.snapshot().crossings, nowMs, params_);
    ch.fresh = true;
    if (event) ch.freshPattern = true;

    refreshOutput();
}

void CameraFusion::refreshOutput() {
    const auto usable = [this](const Channel& ch, std::size_t idx) {
        return params_.cameraEnabled[idx] && ch.tracker.snapshot().valid;
    };

    // Preferred tracker: Horizontal camera first, otherwise the other enabled one.
    Channel* primary = nullptr;
    const bool aUsable = usable(channelA_, 0);
    const bool bUsable = usable(channelB_, 1);

    if (aUsable && params_.cameraAxis[0] == CameraAxis::Horizontal) {
        primary = &channelA_;
    } else if (bUsable && params_.cameraAxis[1] == CameraAxis::Horizontal) {
        primary = &channelB_;
    } else if (aUsable) {
        primary = &channelA_;
    } else if (bUsable) {
        primary = &channelB_;
    }

    FusionOutput out{};
    if (primary != nullptr) {
        const LineTracker::Snapshot& snap = primary->tracker.snapshot();
        out.hasTrack        = true;
        out.trackPosition   = snap.filteredPosition;
        out.rawPosition     = snap.position;
        out.crossings       = snap.crossings;
        out.correlation     = primary->detector.lastCorrelation();
    }

    // Pattern detection runs on every enabled camera; any event counts.
    if (params_.cameraEnabled[0] && channelA_.freshPattern) out.patternDetected = true;
    if (params_.cameraEnabled[1] && channelB_.freshPattern) out.patternDetected = true;

    if (channelA_.fresh) {
        if (params_.cameraAxis[0] == CameraAxis::Horizontal) out.horizontalFresh = true;
        if (params_.cameraAxis[0] == CameraAxis::Vertical) out.verticalFresh = true;
    }
    if (channelB_.fresh) {
        if (params_.cameraAxis[1] == CameraAxis::Horizontal) out.horizontalFresh = true;
        if (params_.cameraAxis[1] == CameraAxis::Vertical) out.verticalFresh = true;
    }

    output_ = out;
}

FusionOutput CameraFusion::takeOutput() {
    FusionOutput out = output_;

    // Clear one-shot flags; the latest track position stays available.
    channelA_.fresh        = false;
    channelA_.freshPattern = false;
    channelB_.fresh        = false;
    channelB_.freshPattern = false;
    output_.patternDetected = false;
    output_.horizontalFresh = false;
    output_.verticalFresh   = false;

    return out;
}

const LineTracker::Snapshot& CameraFusion::snapshot(CameraSlot slot) const {
    return channel(slot).tracker.snapshot();
}

float CameraFusion::correlation(CameraSlot slot) const {
    return channel(slot).detector.lastCorrelation();
}

} // namespace kitty
