/**
 * @file AppTests.cpp
 * @brief Testy integracyjne aplikacji — telemetria, menu OLED, przyciski i pełne przejazdy samochodu.
 *
 * W prostych słowach:
 * Sprawdzają całe autko w symulacji „od wejścia do wyjścia”: co leci po UART, jak reaguje menu
 * i przyciski, jak działa komenda start/stop/reset oraz czy sekwencja zatrzymania przy wzorcu
 * i przeszkodzie kończy się bezpiecznym zatrzymaniem silnika i wyśrodkowaniem serwa.
 */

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

/**
 * @brief Tworzy klatkę toru z dwiema ciemnymi liniami na jasnym tle.
 * @param leftStart Początkowy indeks lewej linii (domyślnie 28).
 * @param rightStart Początkowy indeks prawej linii (domyślnie 96).
 * @return Klatka `LineFrame` z liniami o szerokości 5 pikseli.
 *
 * W prostych słowach:
 * Rysuje prosty obrazek toru używany w testach aplikacji.
 */
LineFrame trackFrame(std::size_t leftStart = 28, std::size_t rightStart = 96) {
    LineFrame f{};
    for (auto& v : f) v = 800;
    for (std::size_t i = 0; i < 5; ++i) {
        f[leftStart + i]  = 100;
        f[rightStart + i] = 100;
    }
    return f;
}

/**
 * @brief Usuwa końcowe spacje z tekstu (albo zwraca pusty napis dla `nullptr`).
 * @param text Tekst wejściowy z wiersza OLED.
 * @return Napis bez końcowych spacji.
 */
std::string trimmed(const char* text) {
    if (text == nullptr) return {};
    std::string s(text);
    const auto last = s.find_last_not_of(' ');
    return last == std::string::npos ? std::string{} : s.substr(0, last + 1);
}

/**
 * @struct RecordingListener
 * @brief Testowy odbiorca zdarzeń komend (`start`, `stop`, `reset`), który tylko liczy ich wywołania.
 *
 * W prostych słowach:
 * Podstawiany pod telemetrię zamiast prawdziwego auta, żeby sprawdzić, czy komendy z UART
 * prawidłowo wywołują żądanie startu, stopu lub resetu.
 */
struct RecordingListener final : CommandListener {
    /** @brief Zlicza żądanie startu wyścigu. */
    void onStartRequested() override { ++start; }
    /** @brief Zlicza żądanie zatrzymania wyścigu. */
    void onStopRequested() override { ++stop; }
    /** @brief Zlicza żądanie resetu parametrów. */
    void onResetRequested() override { ++reset; }
    int start = 0, stop = 0, reset = 0; ///< Liczniki odebranych żądań: startu, stopu i resetu.
};

/**
 * @brief Symuluje naciśnięcie i puszczenie przycisku z odpowiednimi odstępami czasu (debouncing).
 * @param board Symulowana płyta.
 * @param menu Obsługiwane menu.
 * @param id Identyfikator przycisku do wciśnięcia.
 * @param now Bieżący czas symulacji [ms], aktualizowany o kolejne kroki.
 *
 * W prostych słowach:
 * Zamiast jednego kliknięcia wykonuje pełną sekwencję: czeka 200 ms, wciska przycisk,
 * po 10 ms odczytuje menu, puszcza przycisk i po kolejnych 10 ms znów odczytuje menu —
 * dzięki temu przekracza próg 150 ms debouncingu i test widzi jedno poprawne zdarzenie.
 */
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
// Telemetria
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza układ ramki telemetrii, kolejność bajtów i wartości pól po wysłaniu przez UART.
 *
 * W prostych słowach:
 * Buduje ramkę z przykładowymi danymi, wysyła ją przez symulowany UART i sprawdza,
 * czy na kablu pojawiło się 56 bajtów z właściwym nagłówkiem, timestampem i polami kamer,
 * a po skopiowaniu z powrotem do struktury wartości się zgadzają.
 */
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
    // Timestamp [4..7] w kolejności little-endian.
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

    // Stałe przesunięcia bajtów udokumentowanego układu ramki.
    CHECK_EQ(b[24], 2u);    // pole crossingsA
    CHECK_EQ(b[25], 1u);    // pole validA
    CHECK_EQ(b[26], 0x00u); // positionB = -3.5f little-endian (0xC0600000)
    CHECK_EQ(b[27], 0x00u);
    CHECK_EQ(b[28], 0x60u);
    CHECK_EQ(b[29], 0xC0u);
    CHECK_EQ(b[42], 7u);    // pole crossingsB
    CHECK_EQ(b[43], 1u);    // pole validB
    CHECK_EQ(b[47], 0x3Fu); // throttle = 0.625f wysoki bajt
    CHECK_EQ(b[52], 0xD2u); // distanceMm = 1234 (0x04D2)
    CHECK_EQ(b[53], 0x04u);
    CHECK_EQ(b[54], 2u);    // pole stopStage
    CHECK_EQ(b[55], 0u);    // pole reserved
}

/**
 * @brief Sprawdza mapowanie komend UART na parametry i żądania odbiorcy (start/stop/reset).
 */
TEST_CASE(telemetry_uart_commands_map_to_params_and_listener) {
    sim::SimUart uart;
    Params params;
    RecordingListener listener;
    Telemetry telemetry(uart, params, &listener);
    telemetry.init();

    // Połączenie: init podłącza callback RX, wstrzyknięcie bajtu wywołuje handleCommand.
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

    // Nieznane bajty są ignorowane.
    uart.injectRx('?');
    uart.injectRx(0x00);
    CHECK_EQ(listener.start, 1);

    // uartEnabled = false ignoruje każdą komendę.
    params.uartEnabled = false;
    uart.injectRx('+');
    uart.injectRx('r');
    CHECK_NEAR(params.targetThrottle, 0.0f, 1e-5f);
    CHECK_EQ(listener.start, 1);

    // Domyślny listener = nullptr nie może się wysypać.
    Telemetry standalone(uart, params);
    standalone.handleCommand('r');
    standalone.handleCommand('+');
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza renderowanie pozycji menu, zmianę wartości parametrów przyciskami i nawigację PAGE po wszystkich 21 pozycjach.
 */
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

    // '+' zwiększa target throttle o 0.05, '-' zmniejsza.
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0.650");
    tapButton(board, menu, ButtonId::Minus, now);
    CHECK_NEAR(params.targetThrottle, 0.60f, 1e-5f);

    // Ograniczenie na krańcu zakresu.
    params.targetThrottle = 0.99f;
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 1.0f, 1e-5f);
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.targetThrottle, 1.0f, 1e-5f);
    params.targetThrottle = 0.60f;

    // PAGE przechodzi i zawija przez wszystkie 21 pozycji.
    for (uint8_t i = 0; i < 21; ++i) tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");

    // Pozycja 2: Creep throttle (float).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "2/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Creep throttle");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.creepThrottle, 0.30f, 1e-5f);

    // Pozycja 13: Crossings cut (uint8_t, krok 1).
    for (int i = 0; i < 11; ++i) tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "13/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Crossings cut");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.crossingsCut, 1u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1");

    // Pozycja 14: Pattern corr thresh (float, krok 0.01).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "14/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern corr thresh");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "0.580");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_NEAR(params.patternCorrelationThreshold, 0.59f, 1e-5f);

    // Pozycja 15: Pattern timeout ms (uint32_t, krok 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "15/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern timeout ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1500");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.patternDetectTimeoutMs, 1600u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "1600");

    // Pozycja 16: Pattern min crosses (uint8_t, krok 1).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "16/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Pattern min crosses");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "5");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.patternMinCrossings, 6u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "6");

    // Pozycja 17: Pattern stop (bool).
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

    // Pozycja 18: Slowdown ms (uint32_t, krok 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "18/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Slowdown ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "800");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.slowdownMs, 900u);

    // Pozycja 19: Creep timeout ms (uint32_t, krok 100).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "19/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Creep timeout ms");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "3000");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.creepTimeoutMs, 3100u);

    // Pozycja 20: Stop distance mm (uint16_t, krok 10).
    tapButton(board, menu, ButtonId::Page, now);
    CHECK_EQ(trimmed(board.oled().rowText(0)), "20/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Stop distance mm");
    CHECK_EQ(trimmed(board.oled().rowText(4)), "150");
    tapButton(board, menu, ButtonId::Plus, now);
    CHECK_EQ(params.stopDistanceMm, 160u);
    CHECK_EQ(trimmed(board.oled().rowText(4)), "160");

    // Pozycja 21: Telemetry period ms ogranicza się do minimum 1 ms.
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

/**
 * @brief Sprawdza debouncing przycisków, wykrywanie zbocza, żądanie RUN, wyłączanie menu i ponowne włączanie.
 */
TEST_CASE(menu_buttons_debounce_edge_detect_and_run_request) {
    sim::SimBoard board;
    board.init();
    Params params;
    Menu menu(board.display(), board.button(ButtonId::Page), board.button(ButtonId::Plus),
              board.button(ButtonId::Minus), board.button(ButtonId::Run), params);
    menu.init();

    // Trzymanie przycisku to jedno zdarzenie, a nie ciągłe powtórzenia.
    board.pressButton(ButtonId::Plus);
    menu.proc(1000);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    menu.proc(1200);
    menu.proc(1400);
    CHECK_NEAR(params.targetThrottle, 0.65f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1420);

    // Nowe naciśnięcie po oknie debouncingu (600 ms od zaakceptowanego zbocza) działa.
    board.pressButton(ButtonId::Plus);
    menu.proc(1600);
    CHECK_NEAR(params.targetThrottle, 0.70f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1610);

    // Kolejne szybkie naciśnięcie 100 ms po ostatnim zaakceptowanym jest ignorowane ...
    board.pressButton(ButtonId::Plus);
    menu.proc(1700);
    CHECK_NEAR(params.targetThrottle, 0.70f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1710);

    // ... a wolniejsze naciśnięcie 160 ms po ostatnim zaakceptowanym działa.
    board.pressButton(ButtonId::Plus);
    menu.proc(1760);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);
    board.releaseButton(ButtonId::Plus);
    menu.proc(1770);

    // Nic nie wciśnięte -> brak zmian.
    menu.proc(2000);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);

    // RUN żąda startu, wyłącza menu i czyści ekran.
    CHECK(!menu.consumeRunRequest());
    board.pressButton(ButtonId::Run);
    menu.proc(3000);
    CHECK(menu.consumeRunRequest());
    CHECK(!menu.consumeRunRequest()); // jednorazowe
    CHECK(!menu.isEnabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "");

    // Wyłączone menu ignoruje przyciski.
    board.releaseButton(ButtonId::Run);
    board.pressButton(ButtonId::Plus);
    menu.proc(4000);
    CHECK_NEAR(params.targetThrottle, 0.75f, 1e-5f);
    board.releaseButton(ButtonId::Plus);

    // Ponowne włączenie znów rysuje ekran i przyjmuje dane wejściowe.
    menu.enable();
    CHECK(menu.isEnabled());
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");
}

// ---------------------------------------------------------------------------
// Car — pełny symulowany przejazd
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza start auta w menu, brak uruchomionego silnika i wysyłanie telemetrii w stanie spoczynku.
 */
TEST_CASE(car_boots_into_menu_and_pair_with_hardware_hal) {
    sim::SimBoard board;
    Car car{board};
    car.init();

    CHECK(!car.isRunning());
    CHECK(!board.simMotor().enabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");

    // Pętla spoczynku: brak danych z kamery, telemetria i tak leci co 20 ms.
    board.simUart().clearTx();
    for (int i = 0; i < 5; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    // proc() w t = 10, 20, 30, 40, 50 -> telemetria w 20 i 40 (2 ramki).
    CHECK_EQ(board.simUart().tx().size(), 2u * 56u);
    CHECK(!board.simCamera(CameraSlot::A).isFrameReady());
}

/**
 * @brief Sprawdza pełny przejazd: start przyciskiem RUN, jazdę po prostej, telemetrię, komendy UART, stop i reset.
 */
TEST_CASE(car_full_race_start_drive_telemetry_uart_stop_reset) {
    sim::SimBoard board;
    Car car{board};
    car.init();

    // Start przyciskiem RUN.
    board.pressButton(ButtonId::Run);
    board.advanceMs(10);
    car.proc();
    CHECK(car.isRunning());
    CHECK(board.simMotor().enabled());
    CHECK(board.led().outputLevel());
    CHECK_EQ(trimmed(board.oled().rowText(0)), ""); // menu ukryte podczas wyścigu

    // Jazda po prostej przez 1.2 s. Czas symulacji przesuwa się o 10 ms na pętlę.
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

    // Telemetria: ~60 ramek w 1.2 s. Sprawdź dokładnie ostatnią ramkę.
    const std::vector<uint8_t>& tx = board.simUart().tx();
    CHECK(tx.size() >= 55u * 56u);
    CHECK_EQ(tx.size() % 56u, 0u);
    CHECK_EQ(tx[0], 0xAAu);
    CHECK_EQ(tx[1], 0x55u);
    CHECK_EQ(tx[2], 2u);
    TelemetryFrame frame{};
    std::memcpy(&frame, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(frame));
    CHECK_EQ(frame.flags & 0x01u, 0x01u); // jedzie
    CHECK_EQ(frame.flags & 0x02u, 0x00u); // brak aktywnej sekwencji zatrzymania
    CHECK_EQ(frame.flags & 0x04u, 0x00u); // nie zatrzymano
    CHECK_EQ(frame.validA, 1u);
    CHECK_EQ(frame.crossingsA, 4u);
    CHECK_NEAR(frame.filteredPositionA, 1.7f, 0.05f);
    CHECK_NEAR(frame.correlationA, 0.0f, 1e-5f); // płaska scena bez szablonu -> brak dopasowania
    CHECK_NEAR(frame.throttle, expectedThrottle, 2e-3f);
    CHECK_NEAR(frame.steering, expectedSteering, 2e-3f);
    CHECK_EQ(frame.distanceMm, 0xFFFFu);
    CHECK_EQ(frame.stopStage, 0u);
    CHECK_EQ(frame.timestampMs, 1210u);

    // Druga klatka kamery (pionowa, gniazdo B) jest przetwarzana niezależnie.
    board.injectFrame(CameraSlot::B, trackFrame(44, 112));
    board.advanceMs(10);
    car.proc();
    CHECK(car.fusion().snapshot(CameraSlot::B).valid);
    CHECK_NEAR(car.fusion().snapshot(CameraSlot::B).position, 16.0f, 0.5f);
    // ... ale skręcanie nadal korzysta z poziomej kamery A.
    CHECK_NEAR(board.simServo().position(), expectedSteering, 2e-3f);

    // UART: strojenie target throttle na żywo podczas jazdy ('+' x3 -> 0.75).
    for (int i = 0; i < 3; ++i) {
        board.injectUart('+');
        board.advanceMs(5);
        car.proc();
    }
    CHECK_NEAR(car.params().targetThrottle, 0.75f, 1e-5f);

    // UART 's' zatrzymuje auto.
    board.injectUart('s');
    board.advanceMs(10);
    car.proc();
    CHECK(!car.isRunning());
    CHECK(!board.simMotor().enabled());
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
    CHECK_NEAR(board.simServo().position(), 0.0f, 1e-6f);
    CHECK(!board.led().outputLevel());

    // UART 'x' przywraca ustawienia domyślne i ponownie otwiera menu.
    board.injectUart('x');
    board.advanceMs(10);
    car.proc();
    CHECK_NEAR(car.params().targetThrottle, 0.60f, 1e-5f);
    CHECK(!car.isRunning());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "1/21");
    CHECK_EQ(trimmed(board.oled().rowText(2)), "Target throttle");

    // UART 'r' uruchamia wyścig z klawiatury.
    board.injectUart('r');
    board.advanceMs(10);
    car.proc();
    CHECK(car.isRunning());
    CHECK(board.simMotor().enabled());
    CHECK_EQ(trimmed(board.oled().rowText(0)), "");
}

/**
 * @brief Sprawdza sekwencję zatrzymania po wzorcu z użyciem czujnika ultradźwiękowego oraz flagi telemetrii.
 */
TEST_CASE(car_pattern_stop_sequence_with_ultrasonic_and_telemetry_flags) {
    sim::SimBoard board;
    Car car{board};
    car.init();
    car.params().patternDetectTimeoutMs = 0;
    car.params().patternMinCrossings     = 4; // wbudowany szablon ma 4 przejścia przy własnej średniej

    board.injectUart('r');
    board.advanceMs(10);
    car.proc(); // start w t = 10
    CHECK(car.isRunning());

    // Klatka równa wbudowanemu szablonowi wzorca -> silna korelacja.
    LineFrame pattern{};
    const auto& tmpl = PatternDetector::defaultTemplate();
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        pattern[i] = static_cast<uint16_t>(tmpl[i]);
    }

    board.simUart().clearTx();
    board.injectFrame(CameraSlot::A, pattern);
    board.advanceMs(10);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 1u); // Slowing (zwalnianie)
    CHECK(car.fusion().correlation(CameraSlot::A) > 0.58f);

    // Niech minie etap Slowdown (800 ms) -> Creeping przy creepThrottle.
    for (int i = 0; i < 85; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 2u); // Creeping (czołganie)
    CHECK_NEAR(board.simMotor().power(), car.params().creepThrottle, 1e-2f);

    // Flagi telemetrii podczas sekwencji zatrzymania: jedzie + aktywny wzorzec.
    {
        std::vector<uint8_t> tx = board.simUart().tx();
        TelemetryFrame f{};
        std::memcpy(&f, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(f));
        CHECK_EQ(f.flags, 0x03u);
        CHECK_EQ(f.stopStage, 2u);
        CHECK_NEAR(f.correlationA, car.fusion().correlation(CameraSlot::A), 1e-6f);
    }

    // Czujnik zgłasza przeszkodę w granicach stopDistanceMm -> końcowy stop.
    // (krok 20 ms, żeby w tym samym cyklu wysłać świeżą ramkę telemetrii.)
    board.injectDistance(100);
    board.advanceMs(20);
    car.proc();
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 3u); // Stopped (zatrzymany)
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
    CHECK_NEAR(board.simServo().position(), 0.0f, 1e-6f);
    CHECK_NEAR(car.drive().output().throttle, 0.0f, 1e-6f);
    {
        std::vector<uint8_t> tx = board.simUart().tx();
        TelemetryFrame f{};
        std::memcpy(&f, &tx[tx.size() - sizeof(TelemetryFrame)], sizeof(f));
        CHECK_EQ(f.flags & 0x04u, 0x04u); // flaga końcowego stopu
        CHECK_EQ(f.stopStage, 3u);
        CHECK_EQ(f.distanceMm, 100u);
    }

    // Pozostaje zatrzymane; nowy wyścig przez 'r' resetuje sekwencję.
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

/**
 * @brief Sprawdza zatrzymanie po wzorcu bez echa z czujnika — po przekroczeniu czasu czołgania auto staje.
 */
TEST_CASE(car_pattern_stop_without_ultrasonic_times_out) {
    sim::SimBoard board;
    Car car{board};
    car.init();
    car.params().patternDetectTimeoutMs = 0;
    car.params().patternMinCrossings     = 4; // wbudowany szablon ma 4 przejścia przy własnej średniej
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

    // Nigdy nie ma echa: Slowing (100 ms) -> Creeping -> timeout (200 ms) -> Stopped.
    for (int i = 0; i < 35; ++i) {
        board.advanceMs(10);
        car.proc();
    }
    CHECK_EQ(static_cast<uint8_t>(car.drive().stopper().stage()), 3u);
    CHECK_NEAR(board.simMotor().power(), 0.0f, 1e-6f);
}
