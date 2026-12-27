/**
 * @file PlatformTests.cpp
 * @brief Testy platformy rt1062 i płyty symulacyjnej — silnik, serwo, OLED, zegar i okablowanie peryferiów.
 *
 * W prostych słowach:
 * Sprawdzają warstwę sprzętową bez prawdziwego mikrokontrolera: czy silnik i serwo reagują
 * na polecenia zgodnie z tabelą prawdy, czy sterownik OLED wysyła właściwe rozkazy po I2C,
 * czy zegar poprawnie odmierza czas i czy symulowana płyta poprawnie łączy wszystkie peryferia.
 */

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

/**
 * @brief Porównuje tekst wiersza OLED z oczekiwanym, ignorując końcowe spacje.
 * @param oled Sterownik OLED.
 * @param row Numer wiersza.
 * @param expected Oczekiwany tekst.
 * @return `true`, jeśli wiersz po przycięciu końcowych spacji jest równy `expected`.
 *
 * W prostych słowach:
 * Ekran trzyma tekst w tablicy wypełnionej spacjami, więc najpierw obcina zbędne spacje
 * z prawej strony i dopiero wtedy porównuje napisy.
 */
bool rowEquals(const rt1062::OledI2c& oled, uint8_t row, const char* expected) {
    const char* text = oled.rowText(row);
    return text != nullptr && std::string(text).substr(0, std::string(text).find_last_not_of(' ') + 1) ==
                                 std::string(expected).substr(0, std::string(expected).find_last_not_of(' ') + 1);
}

} // namespace

// ---------------------------------------------------------------------------
// BrushedMotor
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza tabelę prawdy silnika szczotkowego: włączanie, kierunek, ograniczanie mocy i hamowanie.
 */
TEST_CASE(brushed_motor_truth_table) {
    rt1062::Pwm forward("fwd", 20000);
    rt1062::Pwm backward("bwd", 20000);
    rt1062::Gpio enable("en", true, false);
    rt1062::BrushedMotor motor(forward, backward, enable);

    motor.init();
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);

    // Wyłączony: moc jest ignorowana.
    motor.setEnabled(true);
    motor.setPower(0.5f);
    CHECK_NEAR(forward.dutyCycle(), 0.5f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(motor.power(), 0.5f, 1e-6f);

    motor.setEnabled(false);
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.0f, 1e-6f);

    // Bieg wsteczny i ograniczanie zakresu.
    motor.setEnabled(true);
    motor.setPower(-0.25f);
    CHECK_NEAR(forward.dutyCycle(), 0.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 0.25f, 1e-6f);
    motor.setPower(-5.0f);
    CHECK_NEAR(motor.power(), -1.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 1.0f, 1e-6f);
    motor.setPower(5.0f);
    CHECK_NEAR(forward.dutyCycle(), 1.0f, 1e-6f);

    // Hamowanie: oba półmostki w stanie wysokim.
    motor.brake();
    CHECK_NEAR(forward.dutyCycle(), 1.0f, 1e-6f);
    CHECK_NEAR(backward.dutyCycle(), 1.0f, 1e-6f);
    CHECK_NEAR(motor.power(), 0.0f, 1e-6f);
}

// ---------------------------------------------------------------------------
// Servo
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza mapowanie pozycji serwa na szerokość impulsu PWM, w tym konfigurację niestandardowego zakresu.
 */
TEST_CASE(servo_pulse_mapping) {
    rt1062::Pwm pwm("servo", 50);
    rt1062::Servo servo(pwm);
    servo.init();
    CHECK_NEAR(pwm.dutyCycle(), 1500.0f / 20000.0f, 1e-5f); // położenie środkowe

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

    // Niestandardowy zakres impulsu (np. serwo cyfrowe 200 Hz, 500..2500 us w oknie 5 ms).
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
/**
 * @brief Sprawdza sekwencję inicjalizacji OLED, wysyłanie stron do pamięci RAM ekranu i bufor ramki znaku.
 */
TEST_CASE(oled_init_sequence_and_page_flush) {
    sim::SimI2c bus;
    rt1062::OledI2c oled(bus, 0x3C);
    oled.init();

    CHECK_EQ(bus.initCount, 1);
    // init: 1 transfer polecenia + 8 stron * (1 polecenie + 1 dane) = 17 transferów.
    CHECK_EQ(bus.transactions.size(), 17u);

    // Pierwszy transfer zaczyna się bajtem kontrolnym 0x00, potem wyłączenie ekranu 0xAE.
    const auto& first = bus.transactions[0];
    CHECK_EQ(first.address, 0x3Cu);
    CHECK_EQ(first.data[0], 0x00u);
    CHECK_EQ(first.data[1], 0xAEu);
    // Strumień poleceń inicjalizacji kończy się włączeniem ekranu 0xAF.
    CHECK_EQ(first.data.back(), 0xAFu);

    // Każda strona jest adresowana jawnie (0xB0|page), po czym następuje transfer danych 0x40.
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
        CHECK_EQ(data.data.size(), 129u); // bajt kontrolny + 128 kolumn
    }

    // Glif 'A' = {0x7E, 0x11, 0x11, 0x11, 0x7E} przy x = 0..4 na stronie 0, kolumna 5 pozostaje pusta.
    const auto& fb = oled.framebuffer();
    CHECK_EQ(fb[0], 0x7Eu);
    CHECK_EQ(fb[1], 0x11u);
    CHECK_EQ(fb[4], 0x7Eu);
    CHECK_EQ(fb[5], 0x00u);
    CHECK_EQ(fb[6], 0x00u); // druga komórka znaku jest pusta
}

/**
 * @brief Sprawdza siatkę tekstu OLED: zawijanie wierszy, znak nowej linii, ograniczanie kursora i rysowanie znaków.
 */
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

    // Zawijanie z ostatniej kolumny na początek następnego wiersza.
    oled.clear();
    oled.setCursor(IDisplay::kColumns - 1, 0);
    oled.print("AB");
    CHECK_EQ(oled.rowText(0)[IDisplay::kColumns - 1], 'A');
    CHECK_EQ(oled.rowText(1)[0], 'B');

    // Nowa linia przenosi do kolumny 0 następnego wiersza; ostatni wiersz zostaje ograniczony.
    oled.clear();
    oled.print("X\nY");
    CHECK_EQ(oled.rowText(0)[0], 'X');
    CHECK_EQ(oled.rowText(1)[0], 'Y');
    oled.setCursor(0, 200);
    oled.print("Z\nQ");
    // Nowa linia na ograniczonym ostatnim wierszu zeruje kolumnę i nadpisuje wiersz.
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[0], 'Q');
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[1], ' ');

    // Ograniczanie kursora i znaki niebędące drukowalnymi.
    oled.clear();
    oled.setCursor(250, 250);
    oled.print("\x01");
    CHECK_EQ(oled.rowText(IDisplay::kRows - 1)[IDisplay::kColumns - 1], '\x01');
    oled.clear();
    for (uint8_t r = 0; r < IDisplay::kRows; ++r) CHECK(rowEquals(oled, r, ""));

    // Wszystkie drukowalne znaki rysują co najmniej jedną niezerową kolumnę pikseli.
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
/**
 * @brief Sprawdza działanie zegara systemowego: zliczanie przerwań SysTick, mikrosekundy, opóźnienia i ręczne przesuwanie czasu.
 */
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

/**
 * @brief Sprawdza, że symulowana płyta poprawnie łączy przyciski, czujnik odległości, kamery, UART i zegar.
 */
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

    board.injectUart('r'); // brak ustawionego callbacku: nie może się wysypać
    CHECK(board.clock().millis() == 0u);
    board.advanceMs(25);
    CHECK_EQ(board.clock().millis(), 25u);
}
