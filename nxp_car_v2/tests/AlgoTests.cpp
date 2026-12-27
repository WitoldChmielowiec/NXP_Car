#include "TestFramework.hpp"

#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/DriveController.hpp"
#include "kitty/algorithms/LineTracker.hpp"
#include "kitty/algorithms/ObstacleStopper.hpp"
#include "kitty/algorithms/PatternDetector.hpp"
#include "kitty/algorithms/Pid.hpp"
#include "kitty/hal/IUltrasonic.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>

using namespace kitty;

namespace {

LineFrame makeTrackFrame(std::size_t leftStart = 28, std::size_t rightStart = 96) {
    LineFrame f{};
    for (auto& v : f) v = 800;
    for (std::size_t i = 0; i < 5; ++i) {
        f[leftStart + i]  = 100;
        f[rightStart + i] = 100;
    }
    return f;
}

std::array<float, kLineCameraPixels> makeBlockTemplate() {
    std::array<float, kLineCameraPixels> t{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        t[i] = ((i / 8) % 2 == 0) ? 200.0f : 800.0f;
    }
    return t;
}

LineFrame frameFromTemplate(const std::array<float, kLineCameraPixels>& t) {
    LineFrame f{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        f[i] = static_cast<uint16_t>(t[i]);
    }
    return f;
}

} // namespace

// ---------------------------------------------------------------------------
// PID
// ---------------------------------------------------------------------------
TEST_CASE(pid_output_is_clamped_and_symmetric) {
    Pid pid(2.0f, 0.5f, 0.1f, 1.0f);
    CHECK_NEAR(pid.calculate(1.0f, 0.0f), 1.0f, 1e-6f); // 2.0*1 + 0.5*1 = 2.5 -> clamp 1
    pid.reset();
    CHECK_NEAR(pid.calculate(0.0f, 1.0f), -1.0f, 1e-6f);
    CHECK_NEAR(pid.kp(), 2.0f, 1e-6f);
    CHECK_NEAR(pid.ki(), 0.5f, 1e-6f);
    CHECK_NEAR(pid.kd(), 0.1f, 1e-6f);
}

TEST_CASE(pid_converges_on_a_first_order_plant) {
    Pid pid(0.8f, 0.4f, 0.0f, 2.0f);
    float value = 0.0f;
    for (int i = 0; i < 200; ++i) {
        const float u = pid.calculate(1.0f, value);
        value += 0.1f * (u - value);
    }
    CHECK_NEAR(value, 1.0f, 0.02f);
}

// ---------------------------------------------------------------------------
// LineTracker
// ---------------------------------------------------------------------------
TEST_CASE(line_tracker_centred_track) {
    Params params;
    LineTracker tracker(params, CameraSlot::A);
    const float pos = tracker.process(makeTrackFrame(28, 96), 0);

    const auto& snap = tracker.snapshot();
    CHECK(snap.valid);
    CHECK_NEAR(snap.position, 0.0f, 0.5f);
    CHECK_NEAR(pos, 1.7f, 0.01f); // raw 0 + default lineOffset[0]
    CHECK_EQ(snap.leftEdge, 96u);
    CHECK_EQ(snap.rightEdge, 32u);
    CHECK(snap.brightness > 700u);
    CHECK_EQ(snap.crossings, 4u); // two transitions (bright->dark, dark->bright) per line
}

TEST_CASE(line_tracker_tracks_shifted_track) {
    Params params;
    LineTracker tracker(params, CameraSlot::A);
    (void)tracker.process(makeTrackFrame(28, 96), 0);

    const float pos = tracker.process(makeTrackFrame(44, 112), 10);
    CHECK_NEAR(tracker.snapshot().position, 16.0f, 0.5f);
    // EMA alpha 0.7 from 1.7 toward 17.7 -> 12.9
    CHECK_NEAR(pos, 12.9f, 0.2f);

    tracker.reset();
    CHECK(!tracker.snapshot().valid);
}

TEST_CASE(line_tracker_counts_crossings) {
    Params params;
    params.frameFilterAlpha = 1.0f; // no temporal mixing for this test
    LineTracker tracker(params, CameraSlot::A);

    LineFrame stripes{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        stripes[i] = ((i / 8) % 2 == 0) ? 100 : 800;
    }
    (void)tracker.process(stripes, 0);
    CHECK(tracker.snapshot().crossings >= 10);
    CHECK(tracker.snapshot().brightness >= 400u);
}

// ---------------------------------------------------------------------------
// PatternDetector
// ---------------------------------------------------------------------------
TEST_CASE(pattern_detector_matches_template_and_is_edge_triggered) {
    const auto tmpl = makeBlockTemplate();
    const LineFrame frame = frameFromTemplate(tmpl);

    PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
    Params params;
    params.patternDetectTimeoutMs = 0;

    detector.reset(0);
    CHECK(detector.update(frame, 6, 0, params));
    CHECK(detector.lastCorrelation() > 0.9f);
    CHECK(detector.isActive());

    // Same frame again: no second event while the pattern stays visible.
    CHECK(!detector.update(frame, 6, 10, params));

    // Pattern disappears -> active clears; pattern returns -> new event.
    LineFrame flat{};
    flat.fill(500);
    CHECK(!detector.update(flat, 0, 20, params));
    CHECK(!detector.isActive());
    CHECK(detector.update(frame, 6, 30, params));
}

TEST_CASE(pattern_detector_requires_crossings_blackout_and_matching_shape) {
    const auto tmpl = makeBlockTemplate();
    const LineFrame frame = frameFromTemplate(tmpl);
    Params params;

    // Not enough crossings (default minimum is 5); the minimum is tunable in Params.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 0;
        params.patternMinCrossings    = 5;
        detector.reset(0);
        CHECK(!detector.update(frame, 4, 0, params));
        CHECK(detector.lastCorrelation() > 0.9f);

        params.patternMinCrossings = 4;
        CHECK(detector.update(frame, 4, 0, params));
        params.patternMinCrossings = 5;
    }

    // Post-start blackout window.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 100;
        detector.reset(0);
        CHECK(!detector.update(frame, 6, 50, params));
        CHECK(detector.lastCorrelation() == 0.0f);
        CHECK(detector.update(frame, 6, 100, params));
    }

    // Flat image has zero correlation and never triggers.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 0;
        detector.reset(0);
        LineFrame flat{};
        flat.fill(600);
        CHECK(!detector.update(flat, 10, 0, params));
        CHECK(detector.lastCorrelation() == 0.0f);
    }

    // Default template is 128 samples and the default detector can be constructed.
    CHECK_EQ(PatternDetector::defaultTemplate().size(), kLineCameraPixels);
    PatternDetector defaultDetector;
    params.patternDetectTimeoutMs = 0;
    defaultDetector.reset(0);
    const LineFrame defaultFrame = frameFromTemplate(PatternDetector::defaultTemplate());
    CHECK(defaultDetector.update(defaultFrame, 8, 0, params));
    CHECK(defaultDetector.lastCorrelation() > 0.9f);
}

// ---------------------------------------------------------------------------
// CameraFusion
// ---------------------------------------------------------------------------
TEST_CASE(camera_fusion_uses_horizontal_camera_for_tracking) {
    Params params;
    CameraFusion fusion(params);
    fusion.reset(0);

    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 0);
    FusionOutput out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK(out.horizontalFresh);
    CHECK(!out.verticalFresh);
    CHECK_NEAR(out.trackPosition, 1.7f, 0.05f);
    CHECK(fusion.snapshot(CameraSlot::A).valid);
    CHECK(!fusion.snapshot(CameraSlot::B).valid);

    // Vertical camera frame feeds its own snapshot but does not replace steering source.
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 10);
    out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK(out.verticalFresh);
    CHECK(fusion.snapshot(CameraSlot::B).valid);
    CHECK_NEAR(out.trackPosition, 1.7f, 0.05f); // still camera A

    // Fresh flags are one-shot.
    out = fusion.takeOutput();
    CHECK(!out.horizontalFresh);
    CHECK(!out.verticalFresh);
}

TEST_CASE(camera_fusion_honours_swapped_roles_and_disabled_cameras) {
    Params params;
    params.cameraAxis[0] = CameraAxis::Vertical;
    params.cameraAxis[1] = CameraAxis::Horizontal;
    CameraFusion fusion(params);
    fusion.reset(0);

    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 0);
    fusion.takeOutput();
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 10);
    FusionOutput out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK_NEAR(out.rawPosition, 16.0f, 0.5f); // now tracking camera B

    params.cameraEnabled[1] = false;
    fusion.reset(0);
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 20);
    CHECK(!fusion.snapshot(CameraSlot::B).valid);
    fusion.reset(0);
    params.cameraAxis[0] = CameraAxis::Unknown;
    params.cameraEnabled[0] = true;
    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 30);
    out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK_NEAR(out.rawPosition, 0.0f, 0.5f);
}

// ---------------------------------------------------------------------------
// ObstacleStopper
// ---------------------------------------------------------------------------
TEST_CASE(obstacle_stopper_two_stage_without_sensor) {
    Params params;
    ObstacleStopper stopper(params);
    CHECK(stopper.stage() == ObstacleStopper::Stage::Inactive);
    CHECK(!stopper.isActive());

    stopper.trigger(1000);
    CHECK(stopper.stage() == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.isActive());

    CHECK(stopper.update(IUltrasonic::kNoEcho, 1500) == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 1800) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 3000) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 4801) == ObstacleStopper::Stage::Stopped);
    CHECK(stopper.isStopped());
    CHECK(!stopper.isActive());

    // Stopped is terminal until reset(); trigger() does not restart it.
    stopper.trigger(5000);
    CHECK(stopper.update(5000, 5100) == ObstacleStopper::Stage::Stopped);
    stopper.reset();
    CHECK(stopper.stage() == ObstacleStopper::Stage::Inactive);
}

TEST_CASE(obstacle_stopper_stops_on_distance) {
    Params params;
    ObstacleStopper stopper(params);

    // Close obstacle during the Slowing stage jumps straight to Stopped.
    stopper.trigger(0);
    CHECK(stopper.update(100, 10) == ObstacleStopper::Stage::Stopped);
    stopper.reset();

    // Far obstacle during Slowing, then approaching during Creeping.
    stopper.trigger(0);
    CHECK(stopper.update(800, 100) == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.update(800, params.slowdownMs) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(300, params.slowdownMs + 10) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(params.stopDistanceMm, params.slowdownMs + 20) ==
          ObstacleStopper::Stage::Stopped);
}

// ---------------------------------------------------------------------------
// DriveController
// ---------------------------------------------------------------------------
TEST_CASE(drive_controller_steering_throttle_and_ramp) {
    Params params;
    DriveController drive(params);
    drive.reset(0);

    FusionOutput fusion{};
    fusion.hasTrack         = true;
    fusion.trackPosition    = 0.0f;
    fusion.patternDetected  = false;

    // Ramp: max 0.1 s of ramp per step -> 2.0 * 0.1 = 0.2 throttle step.
    auto out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK_NEAR(out.throttle, 0.2f, 1e-4f);
    CHECK_NEAR(out.steering, 0.0f, 1e-4f);
    out = drive.update(fusion, IUltrasonic::kNoEcho, 200);
    CHECK_NEAR(out.throttle, 0.4f, 1e-4f);
    for (int i = 0; i < 10; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 300 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.targetThrottle, 1e-4f);

    // Steering: position / servoDivider with a minus sign.
    fusion.trackPosition = 9.5f;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 1500);
    CHECK_NEAR(out.steering, -0.5f, 1e-4f);

    // Corner slowdown: factor = 1 - |pos| * cornerSpeedGain, clamped.
    fusion.trackPosition = 50.0f; // factor 1 - 0.6 = 0.4 -> clamped to 0.55
    for (int i = 0; i < 20; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 1600 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.targetThrottle * params.minCornerFactor, 1e-3f);
    CHECK_NEAR(out.steering, std::clamp(-50.0f / params.servoDivider, -1.0f, 1.0f), 1e-4f);

    // No camera data -> throttle ramps to zero, do not drive blind.
    fusion.hasTrack = false;
    for (int i = 0; i < 30; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 4000 + i * 100);
    }
    CHECK_NEAR(out.throttle, 0.0f, 1e-4f);
}

TEST_CASE(drive_controller_pattern_triggers_stop_sequence) {
    Params params;
    DriveController drive(params);
    drive.reset(0);

    FusionOutput fusion{};
    fusion.hasTrack        = true;
    fusion.trackPosition   = 0.0f;
    fusion.patternDetected = true;

    // Pattern event -> Slowing, throttle target = creepThrottle.
    auto out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Slowing);
    CHECK(!out.stopped);
    for (int i = 0; i < 10; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 200 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.creepThrottle, 1e-3f);

    // After slowdownMs -> Creeping.
    fusion.patternDetected = false;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 100 + params.slowdownMs);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Creeping);

    // Obstacle within stopDistanceMm -> Stopped, throttle 0, steering centred.
    fusion.trackPosition = 10.0f;
    out = drive.update(fusion, 100, 100 + params.slowdownMs + 10);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Stopped);
    CHECK(out.stopped);
    CHECK_NEAR(out.throttle, 0.0f, 1e-6f);
    CHECK_NEAR(out.steering, 0.0f, 1e-6f);

    // patternStopEnabled = false ignores pattern events.
    params.patternStopEnabled = false;
    drive.reset(0);
    fusion.patternDetected = true;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Inactive);
    CHECK(out.throttle > 0.0f);
}
