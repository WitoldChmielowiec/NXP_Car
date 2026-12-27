#pragma once

#include "kitty/Types.hpp"

#include <cstdint>

namespace kitty {

/// Central, runtime-tunable configuration of the car.
///
/// Every module receives a const reference to one shared Params instance.
/// The menu and UART tuning commands mutate it directly; changes take effect
/// on the next control cycle. resetToDefaults() restores compile-time defaults.
struct Params {
    // ---- Drive (single brushed motor, open-loop, no encoder) ----
    float    targetThrottle     = 0.60f;  ///< Cruise throttle on a straight [0..1].
    float    creepThrottle      = 0.25f;  ///< Throttle during pattern slowdown / obstacle creep [0..1].
    float    cornerSpeedGain    = 0.012f; ///< Throttle reduction per pixel of |track position|.
    float    minCornerFactor    = 0.55f;  ///< Lower bound of the corner throttle factor.
    float    throttleRampPerSec = 2.0f;   ///< Max throttle change per second [1/s].

    // ---- Steering (servo, normalized position -1..+1) ----
    float    servoDivider  = 19.0f; ///< Larger = gentler steering: steering = -(position / servoDivider).
    float    steeringTrim  = 0.0f;  ///< Constant steering offset (compensates servo/mechanics).
    float    steeringGain  = 1.0f;  ///< Extra multiplier applied to the steering output.

    // ---- Line tracking (per-camera tuning) ----
    float    lineFilterAlpha         = 0.7f;              ///< EMA alpha for the line position.
    float    lineOffset[kCameraCount] = {1.7f, 0.0f};     ///< Mounting offset subtracted/added per camera.
    float    brightnessMeanAlpha     = 0.3f;              ///< EMA alpha of the long-term brightness.
    float    frameFilterAlpha        = 0.5f;              ///< EMA alpha of the per-pixel frame filter.
    float    crossingsBrightnessMultiplier = 1.0f;        ///< Threshold = brightnessMean * multiplier.
    uint8_t  crossingsCut            = 0;                 ///< Pixels ignored on both sides in crossing detection.

    // ---- Pattern detection (stop zone / finish marker) ----
    float    patternCorrelationThreshold = 0.58f; ///< Min Pearson correlation [0..1].
    uint32_t patternDetectTimeoutMs      = 1500;  ///< Pattern detection is disabled this long after start [ms].
    uint8_t  patternMinCrossings         = 5;     ///< Min dark<->bright crossings in the frame for a pattern match.
    bool     patternStopEnabled          = true;  ///< Master switch for pattern-triggered stopping.

    // ---- Obstacle stopping (optional HC-SR04) ----
    uint16_t slowDownDistanceMm = 400;  ///< Distance below which creeping is preferred [mm].
    uint16_t stopDistanceMm     = 150;  ///< Final stop distance [mm].
    uint32_t slowdownMs         = 800;  ///< Time spent in the Slowdown stage before creeping [ms].
    uint32_t creepTimeoutMs     = 3000; ///< Give up creeping and stop if no echo arrives [ms].

    // ---- Cameras ----
    /// Role of each camera. Default: A = horizontal (line tracking), B = vertical.
    /// Swap once the mounting is confirmed.
    CameraAxis cameraAxis[kCameraCount]    = {CameraAxis::Horizontal, CameraAxis::Vertical};
    bool       cameraEnabled[kCameraCount] = {true, true};

    // ---- Communications ----
    bool     uartEnabled       = true;  ///< Accept UART tuning/drive commands.
    bool     telemetryEnabled  = true;  ///< Emit binary telemetry frames.
    uint32_t telemetryPeriodMs = 20;    ///< Telemetry period [ms].

    void resetToDefaults() {
        *this = Params{};
    }
};

} // namespace kitty
