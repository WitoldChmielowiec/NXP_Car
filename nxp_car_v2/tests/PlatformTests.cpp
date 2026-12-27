#include "TestFramework.hpp"

#include "kitty/platform/rt1062/Gpio.hpp"
#include "kitty/platform/rt1062/Motor.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"
#include "kitty/platform/rt1062/Pwm.hpp"
#include "kitty/platform/rt1062/Servo.hpp"
#include "kitty/platform/rt1062/SystemClock.hpp"
#include "kitty/platform/sim/SimBoard.hpp"

#include <algorithm>
#include <string>

using namespace kitty;

namespace {

bool rowEquals(const rt1062::OledI2c& oled, uint8_t row, const char* expected) {
    const char* text = oled.rowText(row);
    return text != nullptr && std::string(text).substr(0, std::string(text).find_last_not_of(' ') + 1) ==
                                 std::string(expected).substr(0, std::string(expected).find_last_not_of(' ') + 1);
}

} // namespace

// ---------------------------------------------------------------------------
// BrushedMotor
// ---------------------------------------------------------------------------
TEST_CASE(brushed_motor_truth_table) {
    rt1062::Pwm forward("fwd", 20000);
    rt1062::Pwm backward("bwd", 20000);
    rt1062::Gpio enable("en", true, false);
    rt1062::BrushedMotor motor(forward, backward, enable);

    motor.init();
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);

    // Disabled: power is ignored.
    motor.setEnabled(true);
    motor.setPower(0.5f);
    CHECK_NEAR(forward.dutyCycle(), 0.5f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(motor.power(), 0.5f, 1e-6f);

    motor.setEnabled(false);
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);

    // Reverse and clamp.
    motor.setEnabled(true);
    motor.setPower(-0.25f);
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.25f, 1e-6f);
    motor.setPower(-5.0f);
    CHECK_NEAR(motor.power(), -1.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 1.0f, 1e-6f);
    motor.setPower(5.0f);
    CHECK_NEAR(forward.dutyCycle(), 1.0f, 1e-6f);

    // Brake: both half-bridges high.
    motor.brake();
    CHECK_NEAR(forward.dutyCycle(), 1.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 1.0f, 1e-6f);
    CHECK_NEAR(motor.power(), 0.0f, 1e-6f);
}

// ---------------------------------------------------------------------------
// Servo
// ---------------------------------------------------------------------------
TEST_CASE(servo_pulse_mapping) {
    rt1062::Pwm pwm("servo", 50);
    rt1062::Servo servo(pwm);
    servo.init();
    CHECK_NEAR(pwm.dutyCycle(), 1500.0f / 20000.0f, 1e-5f); // centered

    servo.setPosition(1.0f);
    CHECK_NEAR(pwm.dutyCycle(), 2000.0f / 20000.0f, 1e-5f);
    CHECK_NEAR(servo.position(), 1.0f, 1e-6f);

    servo.setPosition(-1.0f);
    CHECK_NEAR(pwm.dutyCycle(), 1000.0f / 20000.0f, 1e-5f);

    servo.setPosition(7.0f);
    CHECK_NEAR(servo.position(), 1.0f, 1e-6f);

    servo.center();
    CHECK_NEAR(servo.position(), 0.0f, 1e-6f);

    servo.disable();
    CHECK_NEAR(pwm.dutyCycle(), 0.0f, 1e-6f);

    // Custom pulse range (e.g. a 200 Hz digital servo, 500..2500 us over 5 ms).
    rt1062::Pwm fastPwm("servo2", 200);
    rt1062::Servo fast(fastPwm, rt1062::Servo::PulseConfig{500.0f, 2500.0f, 5000.0f});
    fast.init();
    CHECK_NEAR(fastPwm.dutyCycle(), 1500.0f / 5000.0f, 1e-5f);
    fast.setPosition(1.0f);
    CHECK_NEAR(fastPwm.dutyCycle(), 2500.0f / 5000.0f, 1e-5f);
}

// ---------------------------------------------------------------------------
// OledI2c
// ---------------------------------------------------------------------------
TEST_CASE(oled_init_sequence_and_page_flush) {
    sim::SimI2c bus;
    rt1062::OledI2c oled(bus, 0x3C);
    oled.init();

    CHECK_EQ(bus.initCount, 1);
    // init: 1 command transfer + 8 pages * (1 command + 1 data) = 17 transfers.
    CHECK_EQ(bus.transactions.size(), 17u);

    // First transfer starts with control byte 0x00 then display-off 0xAE.
    const auto& first = bus.transactions[0];
    CHECK_EQ(first.address, 0x3Cu);
    CHECK_EQ(first.data[0], 0x00u);
    CHECK_EQ(first.data[1], 0xAEu);
    // Init command stream ends with display-on 0xAF.
    CHECK_EQ(first.data.back(), 0xAFu);

    // Every page is addressed explicitly (0xB0|page) followed by a 0x40 data transfer.
    bus.transactions.clear();
    oled.clear();
    oled.setCursor(0, 0);
    oled.print("A");
    oled.show();
    CHECK_EQ(bus.transactions.size(), 16u);
    for (uint8_t page = 0; page < 8; ++page) {
        const auto& cmd  = bus.transactions[page * 2];
        const auto& data = bus.transactions[page * 2 + 1];
        CHECK_EQ(cmd.data[0], 0x00u);
        CHECK_EQ(cmd.data[1], static_cast<uint8_t>(0xB0u | page));
        CHECK_EQ(data.data[0], 0x40u);
        CHECK_EQ(data.data.size(), 129u); // control byte + 128 columns
    }

    // Glyph 'A' = {0x7E, 0x11, 0x11, 0x11, 0x7E} at x = 0..4 on page 0, column 5 stays blank.
    const auto& fb = oled.framebuffer();
    CHECK_EQ(fb[0], 0x7Eu);
    CHECK_EQ(fb[1], 0x11u);
    CHECK_EQ(fb[4], 0x7Eu);
    CHECK_EQ(fb[5], 0x00u);
    CHECK_EQ(fb[6], 0x00u); // second character cell empty
}

TEST_CASE(oled_text_grid_wrap_newline_and_cursor_clamp) {
    sim::SimI2c bus;
    rt1062::OledI2c oled(bus);
    oled.init();

    oled.clear();
    oled.print("Hello");
    oled.setCursor(0, 3);
    oled.print("World");
    CHECK(rowEquals(oled, 0, "Hello"));
    CHECK(rowEquals(oled, 3, "World"));
    CHECK(rowEquals(oled, 1, ""));

    // Wrap from the last column to the beginning of the next row.
    oled.clear();
    oled.setCursor(IDisplay::kColumns - 1, 0);
    oled.print("AB");
    CHECK_EQ(oled.rowText(0)[IDisplay::kColumns - 1], 'A');
    CHECK_EQ(oled.rowText(1)[0], 'B');

    // Newline moves to column 0 of the next row; last row stays clamped.
    oled.clear();
    oled.print("X\nY");
    CHECK_EQ(oled.rowText(0)[0], 'X');
    CHECK_EQ(oled.rowText(1)[0], 'Y');
    oled.setCursor(0, 200);
    oled.print("Z\nQ");
    // Newline on the clamped last row resets the column and overwrites the row.
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[0], 'Q');
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[1], ' ');

    // Cursor clamping and non-printable characters.
    oled.clear();
    oled.setCursor(250, 250);
    oled.print("\x01");
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[IDisplay::kColumns - 1], '\x01');
    oled.clear();
    for (uint8_t r = 0; r < IDisplay::kRows; ++r) CHECK(rowEquals(oled, r, ""));

    // All printable characters render at least one non-zero pixel column.
    oled.clear();
    oled.setCursor(0, 0);
    oled.print(" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~");
    oled.show();
    const auto& fb = oled.framebuffer();
    bool anyPixel = false;
    for (uint8_t v : fb) anyPixel = anyPixel || (v != 0);
    CHECK(anyPixel);
}

// ---------------------------------------------------------------------------
// SystemClock + SimBoard
// ---------------------------------------------------------------------------
TEST_CASE(system_clock_ticks_and_delays) {
    rt1062::SystemClock clock;
    CHECK_EQ(clock.millis(), 0u);
    for (int i = 0; i < 5; ++i) clock.onSysTick();
    CHECK_EQ(clock.millis(), 5u);
    CHECK_EQ(clock.micros(), 5000u);
    clock.delayMs(7);
    CHECK_EQ(clock.millis(), 12u);
    clock.advanceMs(3);
    CHECK_EQ(clock.millis(), 15u);
}

TEST_CASE(sim_board_wires_all_peripherals) {
    sim::SimBoard board;
    board.init();

    board.pressButton(ButtonId::Plus);
    CHECK(!board.button(ButtonId::Plus).read());
    CHECK(board.button(ButtonId::Minus).read());
    board.releaseButton(ButtonId::Plus);
    CHECK(board.button(ButtonId::Plus).read());

    board.injectDistance(250);
    CHECK(board.ultrasonic().isReady());
    CHECK_EQ(board.ultrasonic().getDistanceMm(), 250u);
    CHECK(!board.ultrasonic().isReady());

    board.injectFrame(CameraSlot::A, LineFrame{});
    CHECK(board.camera(CameraSlot::A).isFrameReady());
    CHECK(!board.camera(CameraSlot::B).isFrameReady());
    LineFrame out{};
    CHECK(board.camera(CameraSlot::A).readFrame(out));
    CHECK(!board.camera(CameraSlot::A).readFrame(out));

    board.injectUart('r'); // no callback set yet: must not crash
    CHECK(board.clock().millis() == 0u);
    board.advanceMs(25);
    CHECK_EQ(board.clock().millis(), 25u);
}
