#include "TestFramework.hpp"

#include "kitty/algorithms/PatternDetector.hpp"
#include "kitty/app/Car.hpp"
#include "kitty/app/Menu.hpp"
#include "kitty/app/Telemetry.hpp"
#include "kitty/platform/sim/SimBoard.hpp"

#include <algorithm>
#include <cstring>
#include <string>

using namespace kitty;

namespace {

LineFrame trackFrame(std::size_t leftStart = 28, std::size_t rightStart = 96) {
    LineFrame f{};
    for (auto& v : f) v = 800;
    for (std::size_t i = 0; i < 5; ++i) {
        f[leftStart + i]  = 100;
        f[rightStart + i] = 100;
    }
    return f;
}

std::string trimmed(const char* text) {
    if (text == nullptr) return {};
    std::string s(text);
    const auto last = s.find_last_not_of(' ');
    return last == std::string::npos ? std::string{} : s.substr(0, last + 1);
}

struct RecordingListener final : CommandListener {
    void onStartRequested() override { ++start; }
    void onStopRequested() override { ++stop; }
    void onResetRequested() override { ++reset; }
    int start = 0, stop = 0, reset = 0;
};

/// Press and release a button with enough spacing to pass the 150 ms debounce.
void tapButton(sim::SimBoard& board, Menu& menu, ButtonId id, uint32_t& now) {
    now += 200;
    board.advanceMs(200);
    board.pressButton(id);
    now += 10;
    board.advanceMs(10);
    menu.proc(now);
    board.releaseButton(id);
    now += 10;
    board.advanceMs(10);
    menu.proc(now);
}

} // namespace

// ---------------------------------------------------------------------------
// Telemetry
// ---------------------------------------------------------------------------
TEST_CASE(telemetry_frame_layout_and_uart_output) {
    sim::SimUart uart;
    Params params;
    RecordingListener listener;
    Telemetry telemetry(uart, params, &listener);
    telemetry.init();

    TelemetryFrame frame{};
    frame.flags         = 0x05;
    frame.timestampMs   = 0x11223344;
    frame.positionA     = 1.5f;
    frame.filteredPositionA = 2.25f;
    frame.correlationA  = 0.75f;
    frame.brightnessA   = 776;
    frame.crossingsA    = 2;
    frame.validA        = 1;
    frame.positionB     = -3.5f;
    frame.filteredPositionB = -2.0f;
    frame.correlationB  = 0.1f;
    frame.brightnessB   = 512;
    frame.crossingsB    = 7;
    frame.validB        = 1;
    frame.throttle      = 0.625f;
    frame.steering      = -0.125f;
    frame.distanceMm    = 1234;
    frame.stopStage     = 2;
    telemetry.send(frame);

    CHECK_EQ(uart.tx().size(), 56u);
    const std::vector<uint8_t>& b = uart.tx();
    CHECK_EQ(b[0], 0xAAu);
    CHECK_EQ(b[1], 0x55u);
    CHECK_EQ(b[2], 2u);
    CHECK_EQ(b[3], 0x05u);
    // Timestamp [4..7] little-endian.
    CHECK_EQ(b[4], 0x44u);
    CHECK_EQ(b[5], 0x33u);
    CHECK_EQ(b[6], 0x22u);
    CHECK_EQ(b[7], 0x11u);

    TelemetryFrame decoded{};
    std::memcpy(&decoded, b.data(), sizeof(decoded));
    CHECK_NEAR(decoded.positionA, 1.5f, 1e-6f);
    CHECK_NEAR(decoded.filteredPositionA, 2.25f, 1e-6f);
    CHECK_NEAR(decoded.correlationA, 0.75f, 1e-6f);
    CHECK_EQ(decoded.brightnessA, 776u);
    CHECK_EQ(decoded.crossingsA, 2u);
    CHECK_EQ(decoded.validA, 1u);
    CHECK_NEAR(decoded.positionB, -3.5f, 1e-6f);
    CHECK_NEAR(decoded.filteredPositionB, -2.0f, 1e-6f);
    CHECK_NEAR(decoded.correlationB, 0.1f, 1e-6f);
    CHECK_EQ(decoded.brightnessB, 512u);
    CHECK_EQ(decoded.crossingsB, 7u);
    CHECK_EQ(decoded.validB, 1u);
    CHECK_NEAR(decoded.throttle, 0.625f, 1e-6f);
    CHECK_NEAR(decoded.steering, -0.125f, 1e-6f);
    CHECK_EQ(decoded.distanceMm, 1234u);
    CHECK_EQ(decoded.stopStage, 2u);
    CHECK_EQ(decoded.reserved, 0u);

    // Fixed byte offsets of the documented layout.
    CHECK_EQ(b[24], 2u);    // crossingsA
    CHECK_EQ(b[25], 1u);    // validA
    CHECK_EQ(b[26], 0x00u); // positionB = -3.5f little-endian (0xC0600000)
    CHECK_EQ(b[27], 0x00u);
    CHECK_EQ(b[28], 0x60u);
    CHECK_EQ(b[29], 0xC0u);
    CHECK_EQ(b[42], 7u);    // crossingsB
    CHECK_EQ(b[43], 1u);    // validB
    CHECK_EQ(b[47], 0x3Fu); // throttle = 0.625f high byte
    CHECK_EQ(b[52], 0xD2u); // distanceMm = 1234 (0x04D2)
    CHECK_EQ(b[53], 0x04u);
    CHECK_EQ(b[54], 2u);    // stopStage
    CHECK_EQ(b[55], 0u);    // reserved
}

TEST_CASE(telemetry_uart_commands_map_to_params_and_listener) {
    sim::SimUart uart;
    Params params;
    RecordingListener listener;
    Telemetry telemetry(uart, params, &listener);
    telemetry.init();

    // Wire: init hooks the RX callback, injecting a byte invokes handleCommand.
    uart.injectRx('r');
    uart.injectRx('s');
    uart.injectRx('x');
    CHECK_EQ(listener.start, 1);
    CHECK_EQ(listener.stop, 1);
    CHECK_EQ(listener.reset, 1);

    params.targetThrottle = 0.50f;
    uart.injectRx('+');
    CHECK_NEAR(params.targetThrottle, 0.55f, 1e-5f);
    uart.injectRx('+');
    uart.injectRx('+');
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    uart.injectRx('-');
    CHECK_NEAR(params.targetThrottle, 0.60f, 1e-5f);
    for (int i = 0; i < 30; ++i) uart.injectRx('+');
    CHECK_NEAR(params.targetThrottle, 1.0f, 1e-5f);
    for (int i = 0; i < 30; ++i) uart.injectRx('-');
    CHECK_NEAR(params.targetThrottle, 0.0f, 1e-5f);

    params.servoDivider = 19.0f;
    uart.injectRx('e');
    CHECK_NEAR(params.servoDivider, 19.5f, 1e-5f);
    uart.injectRx('f');
    CHECK_NEAR(params.servoDivider, 19.0f, 1e-5f);
    for (int i = 0; i < 60; ++i) uart.injectRx('f');
    CHECK_NEAR(params.servoDivider, 1.0f, 1e-5f);

    params.steeringTrim = 0.0f;
    uart.injectRx('g');
    CHECK_NEAR(params.steeringTrim, 0.05f, 1e-5f);
    uart.injectRx('h');
    CHECK_NEAR(params.steeringTrim, 0.0f, 1e-5f);

    params.lineFilterAlpha = 0.70f;
    uart.injectRx('k');
    CHECK_NEAR(params.lineFilterAlpha, 0.75f, 1e-5f);
    uart.injectRx('l');
    CHECK_NEAR(params.lineFilterAlpha, 0.70f, 1e-5f);

    params.cornerSpeedGain = 0.012f;
    uart.injectRx('a');
    CHECK_NEAR(params.cornerSpeedGain, 0.014f, 1e-5f);
    uart.injectRx('b');
    CHECK_NEAR(params.cornerSpeedGain, 0.012f, 1e-5f);

    params.patternCorrelationThreshold = 0.58f;
    uart.injectRx('9');
    CHECK_NEAR(params.patternCorrelationThreshold, 0.59f, 1e-5f);
    uart.injectRx('0');
    CHECK_NEAR(params.patternCorrelationThreshold, 0.58f, 1e-5f);

    params.crossingsBrightnessMultiplier = 1.0f;
    uart.injectRx('!');
    CHECK_NEAR(params.crossingsBrightnessMultiplier, 1.05f, 1e-5f);
    uart.injectRx('@');
    CHECK_NEAR(params.crossingsBrightnessMultiplier, 1.0f, 1e-5f);

    const bool before = params.telemetryEnabled;
    uart.injectRx('t');
    CHECK(params.telemetryEnabled != before);
    uart.injectRx('t');
    CHECK(params.telemetryEnabled == before);

    // Unknown bytes are ignored.
    uart.injectRx('?');
    uart.injectRx(0x00);
    CHECK_EQ(listener.start, 1);

    // uartEnabled = false ignores every command.
    params.uartEnabled = false;
    uart.injectRx('+');
    uart.injectRx('r');
    CHECK_NEAR(params.targetThrottle, 0.0f, 1e-5f);
    CHECK_EQ(listener.start, 1);

    // Default listener = nullptr must not crash.
    Telemetry standalone(uart, params);
    standalone.handleCommand('r');
    standalone.handleCommand('+');
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------
TEST_CASE(menu_renders_items_and_adjusts_params) {
    sim::SimBoard board;
    board.init();
    Params params;
    Menu menu(board.display(), board.button(ButtonId::Page), board.button(ButtonId::Plus),
              board.button(ButtonId::Minus), board.button(ButtonId::Run), params);
    menu.init();

    CHECK(menu.isEnabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0.600");
    CHECK_EQ(trimmed(board.oled().rowText(7)), "PAGE  +  -  RUN");

    uint32_t now = 1000;

    // '+' increases target throttle by 0.05, '-' decreases it.
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0.650");
    tapButton(board, menu, ButtonId::Minus, now);
    CHECK_NEAR(params.targetThrottle, 0.60f, 1e-5f);

    // Clamped at the range limit.
    params.targetThrottle = 0.99f;
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 1.0f, 1e-5f);
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 1.0f, 1e-5f);
    params.targetThrottle = 0.60f;

    // PAGE advances and wraps through all 21 items.
    for (uint8_t i = 0; i < 21; ++i) tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");

    // Item 2: Creep throttle (float).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "2/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Creep throttle");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.creepThrottle, 0.30f, 1e-5f);

    // Item 13: Crossings cut (uint8_t, step 1).
    for (int i = 0; i < 11; ++i) tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "13/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Crossings cut");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.crossingsCut, 1u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1");

    // Item 14: Pattern corr thresh (float, step 0.01).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "14/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern corr thresh");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0.580");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.patternCorrelationThreshold, 0.59f, 1e-5f);

    // Item 15: Pattern timeout ms (uint32_t, step 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "15/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern timeout ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1500");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.patternDetectTimeoutMs, 1600u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1600");

    // Item 16: Pattern min crosses (uint8_t, step 1).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "16/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern min crosses");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "5");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.patternMinCrossings, 6u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "6");

    // Item 17: Pattern stop (bool).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "17/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern stop");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "[ ON ]");
    tapButton(board, menu, ButtonId::Minus, now);
    CHECK(!params.patternStopEnabled);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "[ OFF ]");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK(params.patternStopEnabled);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "[ ON ]");

    // Item 18: Slowdown ms (uint32_t, step 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "18/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Slowdown ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "800");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.slowdownMs, 900u);

    // Item 19: Creep timeout ms (uint32_t, step 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "19/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Creep timeout ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "3000");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.creepTimeoutMs, 3100u);

    // Item 20: Stop distance mm (uint16_t, step 10).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "20/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Stop distance mm");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "150");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.stopDistanceMm, 160u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "160");

    // Item 21: Telemetry period ms clamps at 1 ms minimum.
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "21/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Telemetry period ms");
    params.telemetryPeriodMs = 5;
    tapButton(board, menu, ButtonId::Minus, now);
    CHECK_EQ(params.telemetryPeriodMs, 1u);
    tapButton(board, menu, ButtonId::Minus, now);
    CHECK_EQ(params.telemetryPeriodMs, 1u);
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.telemetryPeriodMs, 6u);
}

TEST_CASE(menu_buttons_debounce_edge_detect_and_run_request) {
    sim::SimBoard board;
    board.init();
    Params params;
    Menu menu(board.display(), board.button(ButtonId::Page), board.button(ButtonId::Plus),
              board.button(ButtonId::Minus), board.button(ButtonId::Run), params);
    menu.init();

    // Holding the button is one event, not continuous repeats.
    board.pressButton(ButtonId::Plus);
    menu.proc(1000);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    menu.proc(1200);
    menu.proc(1400);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1420);

    // A new press after the debounce window (600 ms since the accepted edge) works.
    board.pressButton(ButtonId::Plus);
    menu.proc(1600);
    CHECK_NEAR(params.targetThrottle, 0.70f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1610);

    // Another quick tap 100 ms after the last accepted press is ignored ...
    board.pressButton(ButtonId::Plus);
    menu.proc(1700);
    CHECK_NEAR(params.targetThrottle, 0.70f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1710);

    // ... and a slower tap 160 ms after the last accepted press works.
    board.pressButton(ButtonId::Plus);
    menu.proc(1760);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1770);

    // Nothing pressed -> no changes.
    menu.proc(2000);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);

    // RUN requests start, disables the menu and clears the display.
    CHECK(!menu.consumeRunRequest());
    board.pressButton(ButtonId::Run);
    menu.proc(3000);
    CHECK(menu.consumeRunRequest());
    CHECK(!menu.consumeRunRequest()); // one-shot
    CHECK(!menu.isEnabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "");

    // Disabled menu ignores buttons.
    board.releaseButton(ButtonId::Run);
    board.pressButton(ButtonId::Plus);
    menu.proc(4000);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);
    board.releaseButton(ButtonId::Plus);

    // Re-enabling renders again and accepts input after init-like reset.
    menu.enable();
    CHECK(menu.isEnabled());
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");
}

// ---------------------------------------------------------------------------
// Car — full simulated run
// ---------------------------------------------------------------------------
TEST_CASE(car_boots_into_menu_and_pair_with_hardware_hal) {
    sim::SimBoard board;
    Car car{board};
    car.init();

    CHECK(!car.isRunning());
    CHECK(!board.simMotor().enabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");

    // Idle loop: no camera data, telemetry still flows at 20 ms period.
    board.simUart().clearTx();
    for (int i = 0; i < 5; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    // proc() at t = 10, 20, 30, 40, 50 -> telemetry at 20 and 40 (2 frames).
    CHECK_EQ(board.simUart().tx().size(), 2u * 56u);
    CHECK(!board.simCamera(CameraSlot::A).isFrameReady());
}

TEST_CASE(car_full_race_start_drive_telemetry_uart_stop_reset) {
    sim::SimBoard board;
    Car car{board};
    car.init();

    // Start with the RUN button.
    board.pressButton(ButtonId::Run);
    board.advanceMs(10);
    car.proc();
    CHECK(car.isRunning());
    CHECK(board.simMotor().enabled());
    CHECK(board.led().outputLevel());
    CHECK_EQ(trimmed(board.oled().rowText(0)), ""); // menu hidden during the race

    // Drive on a straight track for 1.2 s. Simulated time advances by 10 ms per loop.
    const LineFrame straight = trackFrame(28, 96);
    board.simUart().clearTx();
    for (int i = 0; i < 120; ++i) {
        board.injectFrame(CameraSlot::A, straight);
        board.advanceMs(10);
        car.proc();
    }

    const float expectedFactor  = 1.0f - 1.7f * car.params().cornerSpeedGain;
    const float expectedThrottle = car.params().targetThrottle * expectedFactor;
    const float expectedSteering = -(1.7f / car.params().servoDivider) * car.params().steeringGain +
                                   car.params().steeringTrim;

    CHECK_NEAR(board.simMotor().power(), expectedThrottle, 1e-3f);
    CHECK_NEAR(board.simServo().position(), expectedSteering, 1e-3f);
    CHECK(car.fusion().snapshot(CameraSlot::A).valid);
    CHECK(car.fusion().snapshot(CameraSlot::A).position >= 0.0f);
    CHECK_NEAR(car.fusion().snapshot(CameraSlot::A).position, 0.0f, 0.1f);

    // Telemetry: ~60 frames over 1.2 s. Check the last frame in detail.
    const std::vector<uint8_t>& tx = board.simUart().tx();
    CHECK(tx.size() >= 55u * 56u);
    CHECK_EQ(tx.size() % 56u, 0u);
    CHECK_EQ(tx[0], 0xAAu);
    CHECK_EQ(tx[1], 0x55u);
    CHECK_EQ(tx[2], 2u);
    TelemetryFrame frame{};
    std::memcpy(&frame, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(frame));
    CHECK_EQ(frame.flags & 0x01u, 0x01u); // running
    CHECK_EQ(frame.flags & 0x02u, 0x00u); // no stop sequence active
    CHECK_EQ(frame.flags & 0x04u, 0x00u); // not stopped
    CHECK_EQ(frame.validA, 1u);
    CHECK_EQ(frame.crossingsA, 4u);
    CHECK_NEAR(frame.filteredPositionA, 1.7f, 0.05f);
    CHECK_NEAR(frame.correlationA, 0.0f, 1e-5f); // flat template-less scene -> no match
    CHECK_NEAR(frame.throttle, expectedThrottle, 2e-3f);
    CHECK_NEAR(frame.steering, expectedSteering, 2e-3f);
    CHECK_EQ(frame.distanceMm, 0xFFFFu);
    CHECK_EQ(frame.stopStage, 0u);
    CHECK_EQ(frame.timestampMs, 1210u);

    // A second camera frame (vertical, slot B) is processed independently.
    board.injectFrame(CameraSlot::B, trackFrame(44, 112));
    board.advanceMs(10);
    car.proc();
    CHECK(car.fusion().snapshot(CameraSlot::B).valid);
    CHECK_NEAR(car.fusion().snapshot(CameraSlot::B).position, 16.0f, 0.5f);
    // ... but steering keeps using the horizontal camera A.
    CHECK_NEAR(board.simServo().position(), expectedSteering, 2e-3f);

    // UART: tune target throttle live while driving ('+' x3 -> 0.75).
    for (int i = 0; i < 3; ++i) {
        board.injectUart('+');
        board.advanceMs(5);
        car.proc();
    }
    CHECK_NEAR(car.params().targetThrottle, 0.75f, 1e-5f);

    // UART 's' stops the car.
    board.injectUart('s');
    board.advanceMs(10);
    car.proc();
    CHECK(!car.isRunning());
    CHECK(!board.simMotor().enabled());
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
    CHECK_NEAR(board.simServo().position(), 0.0f, 1e-6f);
    CHECK(!board.led().outputLevel());

    // UART 'x' restores defaults and re-opens the menu.
    board.injectUart('x');
    board.advanceMs(10);
    car.proc();
    CHECK_NEAR(car.params().targetThrottle, 0.60f, 1e-5f);
    CHECK(!car.isRunning());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");

    // UART 'r' starts a race from the keyboard.
    board.injectUart('r');
    board.advanceMs(10);
    car.proc();
    CHECK(car.isRunning());
    CHECK(board.simMotor().enabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "");
}

TEST_CASE(car_pattern_stop_sequence_with_ultrasonic_and_telemetry_flags) {
    sim::SimBoard board;
    Car car{board};
    car.init();
    car.params().patternDetectTimeoutMs = 0;
    car.params().patternMinCrossings     = 4; // the built-in template has 4 crossings at its own mean

    board.injectUart('r');
    board.advanceMs(10);
    car.proc(); // start at t = 10
    CHECK(car.isRunning());

    // Frame equal to the built-in pattern template -> strong correlation.
    LineFrame pattern{};
    const auto& tmpl = PatternDetector::defaultTemplate();
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        pattern[i] = static_cast<uint16_t>(tmpl[i]);
    }

    board.simUart().clearTx();
    board.injectFrame(CameraSlot::A, pattern);
    board.advanceMs(10);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 1u); // Slowing
    CHECK(car.fusion().correlation(CameraSlot::A) > 0.58f);

    // Let the Slowdown stage elapse (800 ms) -> Creeping at creep throttle.
    for (int i = 0; i < 85; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 2u); // Creeping
    CHECK_NEAR(board.simMotor().power(), car.params().creepThrottle, 1e-2f);

    // Telemetry flags during the stop sequence: running + pattern active.
    {
        std::vector<uint8_t> tx = board.simUart().tx();
        TelemetryFrame f{};
        std::memcpy(&f, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(f));
        CHECK_EQ(f.flags, 0x03u);
        CHECK_EQ(f.stopStage, 2u);
        CHECK_NEAR(f.correlationA, car.fusion().correlation(CameraSlot::A), 1e-6f);
    }

    // Ultrasonic reports an obstacle within stopDistanceMm -> final stop.
    // (20 ms step so a fresh telemetry frame is emitted in the same cycle.)
    board.injectDistance(100);
    board.advanceMs(20);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 3u); // Stopped
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
    CHECK_NEAR(board.simServo().position(), 0.0f, 1e-6f);
    CHECK_NEAR(car.drive().output().throttle, 0.0f, 1e-6f);
    {
        std::vector<uint8_t> tx = board.simUart().tx();
        TelemetryFrame f{};
        std::memcpy(&f, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(f));
        CHECK_EQ(f.flags & 0x04u, 0x04u); // final stop flag
        CHECK_EQ(f.stopStage, 3u);
        CHECK_EQ(f.distanceMm, 100u);
    }

    // Stays stopped; a new race via 'r' resets the sequence.
    for (int i = 0; i < 10; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
    board.injectUart('r');
    board.advanceMs(10);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 0u);
}

TEST_CASE(car_pattern_stop_without_ultrasonic_times_out) {
    sim::SimBoard board;
    Car car{board};
    car.init();
    car.params().patternDetectTimeoutMs = 0;
    car.params().patternMinCrossings     = 4; // the built-in template has 4 crossings at its own mean
    car.params().slowdownMs         = 100;
    car.params().creepTimeoutMs     = 200;

    board.injectUart('r');
    board.advanceMs(10);
    car.proc();

    LineFrame pattern{};
    const auto& tmpl = PatternDetector::defaultTemplate();
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        pattern[i] = static_cast<uint16_t>(tmpl[i]);
    }
    board.injectFrame(CameraSlot::A, pattern);
    board.advanceMs(10);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 1u);

    // No echo ever: Slowing (100 ms) -> Creeping -> timeout (200 ms) -> Stopped.
    for (int i = 0; i < 35; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 3u);
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
}
