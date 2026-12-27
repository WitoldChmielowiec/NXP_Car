// Host simulator demo for NXP_Car v2.
//
// Runs the complete firmware (Car + all algorithms) against SimBoard on a
// procedural track:
//   0.0 .. 1.5 s  straight -> throttle ramps up, steering trims to mounting offset
//   1.5 .. 3.5 s  chicane  -> line shifts left/right, corner slowdown and steering
//   3.5 s         pattern -> built-in stop template appears, two-stage stop sequence
//   4.5 s         obstacle within stopDistanceMm -> final stop
// Prints a state line every 250 ms and the decoded telemetry frame at the end.

#include "kitty/app/Car.hpp"
#include "kitty/algorithms/PatternDetector.hpp"
#include "kitty/platform/sim/SimBoard.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

using namespace kitty;

LineFrame makeTrackFrame(float trackOffset, float floorLevel = 800.0f, float lineLevel = 100.0f) {
    LineFrame frame{};
    frame.fill(static_cast<uint16_t>(floorLevel));

    // Two dark lines, base positions [28..32] and [96..100], shifted by trackOffset.
    const int leftBase  = 28 + static_cast<int>(std::lround(trackOffset));
    const int rightBase = 96 + static_cast<int>(std::lround(trackOffset));
    for (int i = 0; i < 5; ++i) {
        const int l = leftBase + i;
        const int r = rightBase + i;
        if (l >= 0 && l < static_cast<int>(kLineCameraPixels))
            frame[static_cast<std::size_t>(l)] = static_cast<uint16_t>(lineLevel);
        if (r >= 0 && r < static_cast<int>(kLineCameraPixels))
            frame[static_cast<std::size_t>(r)] = static_cast<uint16_t>(lineLevel);
    }
    return frame;
}

LineFrame makePatternFrame() {
    LineFrame frame{};
    const auto& tmpl = PatternDetector::defaultTemplate();
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        frame[i] = static_cast<uint16_t>(tmpl[i]);
    }
    return frame;
}

const char* stageName(ObstacleStopper::Stage stage) {
    switch (stage) {
        case ObstacleStopper::Stage::Inactive: return "Inactive";
        case ObstacleStopper::Stage::Slowing:  return "Slowing";
        case ObstacleStopper::Stage::Creeping: return "Creeping";
        case ObstacleStopper::Stage::Stopped:  return "Stopped";
    }
    return "?";
}

} // namespace

int main() {
    sim::SimBoard board;
    Car           car{board};
    car.init();
    // The built-in template has 4 crossings at its own mean brightness, so the
    // demo lowers the minimum (a tuning value, normally set in Params/menu).
    car.params().patternMinCrossings = 4;

    std::printf("== NXP_Car v2 host simulator ==\n");
    std::printf("OLED menu (not connected to a display in this demo):\n");
    for (uint8_t row = 0; row < IDisplay::kRows; ++row) {
        std::printf("  |%-21s|\n", board.oled().rowText(row));
    }
    std::printf("\nPress RUN (via UART 'r') and drive the simulated track:\n");
    std::printf(" t[ms]  pos[px]  thr    steer   stage     notes\n");
    std::printf("-------------------------------------------------------------\n");

    // Start the race over the UART command interface.
    board.injectUart('r');
    board.advanceMs(10);
    car.proc();

    board.simUart().clearTx(); // drop the telemetry frame from the start cycle

    for (int step = 0; step < 600; ++step) { // 6 s simulated time, 10 ms steps
        const uint32_t tMs = board.clock().millis();
        const float    t   = static_cast<float>(tMs) / 1000.0f;

        if (t < 1.5f) {
            board.injectFrame(CameraSlot::A, makeTrackFrame(0.0f));
        } else if (t < 3.5f) {
            // Chicane: +/-14 px sine between 1.5 s and 3.5 s.
            const float offset = 14.0f * std::sin((t - 1.5f) * 3.14159f * 1.5f);
            board.injectFrame(CameraSlot::A, makeTrackFrame(offset));
        } else if (t < 3.7f) {
            board.injectFrame(CameraSlot::A, makePatternFrame());
        }
        // After 3.7 s no new frames: the car keeps using the last valid position.

        // Obstacle appears at 4.5 s while the car is creeping.
        if (t >= 4.5f && t < 4.51f) board.injectDistance(110);

        board.advanceMs(10);
        car.proc();

        if (step % 25 == 0) {
            const auto& snap = car.fusion().snapshot(CameraSlot::A);
            const auto  stage = car.drive().stopper().stage();
            const char* note  = t >= 4.5f ? "obstacle" : (t >= 3.5f ? "pattern" : "");
            std::printf("%6u  %+7.2f  %.3f  %+.3f  %-8s  %s%s\n", tMs,
                        static_cast<double>(snap.filteredPosition),
                        static_cast<double>(car.drive().output().throttle),
                        static_cast<double>(car.drive().output().steering), stageName(stage),
                        stage == ObstacleStopper::Stage::Stopped ? "FINAL STOP " : "", note);
        }
    }

    // Decode the last telemetry frame that went out over UART.
    const std::vector<uint8_t>& tx = board.simUart().tx();
    if (tx.size() >= sizeof(TelemetryFrame)) {
        TelemetryFrame frame{};
        std::memcpy(&frame, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(frame));
        std::printf("\nLast telemetry frame (%u bytes on UART, total %u bytes):\n",
                    static_cast<unsigned>(sizeof(TelemetryFrame)),
                    static_cast<unsigned>(tx.size()));
        std::printf("  sync=0x%02X%02X version=%u flags=0x%02X timestamp=%u ms\n", frame.sync0, frame.sync1,
                    frame.version, frame.flags, frame.timestampMs);
        std::printf("  camA: pos=%+.2f filtered=%+.2f corr=%.3f brightness=%u crossings=%u valid=%u\n",
                    static_cast<double>(frame.positionA), static_cast<double>(frame.filteredPositionA),
                    static_cast<double>(frame.correlationA), frame.brightnessA, frame.crossingsA,
                    frame.validA);
        std::printf("  camB: pos=%+.2f filtered=%+.2f corr=%.3f brightness=%u crossings=%u valid=%u\n",
                    static_cast<double>(frame.positionB), static_cast<double>(frame.filteredPositionB),
                    static_cast<double>(frame.correlationB), frame.brightnessB, frame.crossingsB,
                    frame.validB);
        std::printf("  throttle=%.3f steering=%+.3f distance=%u mm stage=%u\n",
                    static_cast<double>(frame.throttle), static_cast<double>(frame.steering), frame.distanceMm,
                    frame.stopStage);
    }

    const bool ok = car.drive().stopper().stage() == ObstacleStopper::Stage::Stopped &&
                    board.simMotor().power() == 0.0f;
    std::printf("\nSimulation %s\n", ok ? "finished: car stopped at the obstacle" : "did NOT stop");
    return ok ? 0 : 1;
}
