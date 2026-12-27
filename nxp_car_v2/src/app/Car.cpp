/**
 * @file Car.cpp
 * @brief Implementacja koordynatora `Car` — menu, kamery, sterowanie jazdą i telemetria w jednej pętli.
 *
 * W prostych słowach:
 * Ten plik spina wszystkie klocki nowego samochodu w jedną całość. W każdej iteracji pętli
 * sprawdza komendy z UART, obsługuje menu, zbiera klatki z obu kamer, a gdy auto jedzie —
 * oblicza moc silnika i kąt skrętu. Na końcu wysyła paczkę telemetrii do komputera.
 */

#include "kitty/app/Car.hpp"

#include "kitty/hal/ILineCamera.hpp"
#include "kitty/hal/IUltrasonic.hpp"

namespace kitty {

namespace {
constexpr uint8_t kFlagRunning       = 0x01; ///< Bit flagi telemetrii: trwa przejazd.
constexpr uint8_t kFlagPatternActive = 0x02; ///< Bit flagi telemetrii: aktywna procedura wzorca/zatrzymania.
constexpr uint8_t kFlagStopped       = 0x04; ///< Bit flagi telemetrii: osiągnięto pełny stop.
} // namespace

/**
 * @brief Konstruktor koordynatora samochodu.
 * @param board Referencja do płytki sprzętowej.
 *
 * W prostych słowach:
 * Tworzy parametry i wszystkie podmoduły, przekazując im referencje do płytki lub wspólnych ustawień.
 */
Car::Car(IBoard& board)
    : board_(board),
      params_(),
      fusion_(params_),
      drive_(params_),
      menu_(board_.display(), board_.button(ButtonId::Page), board_.button(ButtonId::Plus),
            board_.button(ButtonId::Minus), board_.button(ButtonId::Run), params_),
      telemetry_(board_.uart(), params_, this) {}

/**
 * @brief Inicjalizuje płytkę oraz wszystkie podmoduły.
 *
 * W prostych słowach:
 * Przygotowuje sprzęt, telemetrię, fuzję kamer, kontroler jazdy i menu. Można wywołać tylko raz —
 * kolejne wywołania są ignorowane.
 */
void Car::init() {
    if (initialized_) return;

    board_.init();
    telemetry_.init();

    const uint32_t now = board_.clock().millis();
    fusion_.reset(now);
    drive_.reset(now);
    menu_.init();

    lastTelemetryMs_ = now;
    lastDistanceMm_  = IUltrasonic::kNoEcho;
    initialized_     = true;
}

/**
 * @brief Główna pętla aplikacji — obsługuje komendy, menu, kamery, jazdę i telemetrię.
 *
 * W prostych słowach:
 * Wywoływana bez przerwy z `main()`. Najpierw stosuje zalatchowane komendy z UART, potem
 * obsługuje menu i ewentualny start. Następnie czyta kamery i — jeśli auto jedzie — liczy
 * sterowanie serwem i silnikiem. Na końcu wysyła telemetrię.
 */
void Car::proc() {
    if (!initialized_) return;

    const uint32_t now = board_.clock().millis();

    // Komendy z UART są zapamiętywane w przerwaniu RX i wykonywane dopiero tutaj.
    if (pendingReset_) {
        pendingReset_ = false;
        reset();
    }
    if (pendingStop_) {
        pendingStop_ = false;
        stop();
    }

    // Menu (OLED + 4 przyciski) jest aktywne tylko przed rozpoczęciem przejazdu.
    if (menu_.isEnabled()) menu_.proc(now);
    if (menu_.consumeRunRequest() || pendingStart_) {
        pendingStart_ = false;
        start(now);
    }

    pollCameras(now);
    const FusionOutput fusionOut = fusion_.takeOutput();

    if (running_) {
        readDistance();
        const DriveController::Output out = drive_.update(fusionOut, lastDistanceMm_, now);
        board_.servo().setPosition(out.steering);
        board_.motor().setPower(out.throttle);
    } else {
        board_.motor().setPower(0.0f);
    }

    sendTelemetry(now);
}

/**
 * @brief Rozpoczyna przejazd i przygotowuje auto do jazdy.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Zapisuje czas startu, zeruje algorytmy kamer i kontroler jazdy, zamyka menu, centruje serwo,
 * włącza silnik i zapala diodę statusu.
 */
void Car::start(uint32_t nowMs) {
    running_         = true;
    raceStartMs_     = nowMs;
    lastTelemetryMs_ = nowMs;
    fusion_.reset(nowMs); // restartuje czas blokady detekcji wzorca
    drive_.reset(nowMs);
    menu_.disable();
    board_.servo().center();
    board_.motor().setEnabled(true);
    board_.motor().setPower(0.0f);
    board_.statusLed().write(true);
}

/**
 * @brief Zatrzymuje przejazd i wyłącza napęd.
 *
 * W prostych słowach:
 * Gaśnie silnik, serwo wraca na środek, a dioda statusu gaśnie.
 */
void Car::stop() {
    running_ = false;
    board_.motor().setPower(0.0f);
    board_.motor().setEnabled(false);
    board_.servo().center();
    board_.statusLed().write(false);
}

/**
 * @brief Przywraca ustawienia domyślne i resetuje cały stan samochodu.
 *
 * W prostych słowach:
 * Zeruje parametry do wartości z kodu, zatrzymuje auto, restartuje algorytmy i ponownie
 * włącza menu, żeby można było od nowa ustawić przejazd.
 */
void Car::reset() {
    params_.resetToDefaults();
    if (running_) stop();
    const uint32_t now = board_.clock().millis();
    fusion_.reset(now);
    drive_.reset(now);
    lastDistanceMm_  = IUltrasonic::kNoEcho;
    lastTelemetryMs_ = now;
    pendingStart_    = false;
    pendingStop_     = false;
    menu_.enable();
}

/**
 * @brief Zgłasza prośbę startu (z komendy UART `'r'`).
 *
 * W prostych słowach:
 * Nie uruchamia auta od razu — tylko zapamiętuje prośbę, którą `proc()` wykona w bezpiecznym momencie.
 */
void Car::onStartRequested() {
    pendingStart_ = true;
}

/**
 * @brief Zgłasza prośbę zatrzymania (z komendy UART `'s'`).
 *
 * W prostych słowach:
 * Zapamiętuje prośbę stopu do wykonania w pętli głównej.
 */
void Car::onStopRequested() {
    pendingStop_ = true;
}

/**
 * @brief Zgłasza prośbę resetu parametrów (z komendy UART `'x'`).
 *
 * W prostych słowach:
 * Zapamiętuje prośbę resetu do wykonania w pętli głównej.
 */
void Car::onResetRequested() {
    pendingReset_ = true;
}

/**
 * @brief Odczytuje gotowe klatki z obu kamer i przekazuje je do fuzji kamer.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Sprawdza po kolei kamerę A i kamerę B; jeśli któraś ma nową klatkę, oddaje ją do `CameraFusion`.
 */
void Car::pollCameras(uint32_t nowMs) {
    for (std::size_t i = 0; i < kCameraCount; ++i) {
        const CameraSlot slot = i == 0 ? CameraSlot::A : CameraSlot::B;
        ILineCamera& cam      = board_.camera(slot);
        LineFrame frame{};
        if (cam.isFrameReady() && cam.readFrame(frame)) {
            fusion_.submit(slot, frame, nowMs);
        }
    }
}

/**
 * @brief Odczytuje aktualny pomiar odległości z czujnika ultradźwiękowego.
 *
 * W prostych słowach:
 * Jeśli czujnik ma świeży wynik, zapisuje go do `lastDistanceMm_`; w przeciwnym razie
 * zostaje poprzednia wartość.
 */
void Car::readDistance() {
    IUltrasonic& sensor = board_.ultrasonic();
    if (sensor.isReady()) {
        lastDistanceMm_ = sensor.getDistanceMm();
    }
}

/**
 * @brief Wysyła ramkę telemetrii, jeśli jest to dozwolone i minął okres wysyłania.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Pilnuje, żeby telemetria nie zapchała łącza — wysyła ją tylko wtedy, gdy jest włączona
 * i od poprzedniej ramki upłynął czas `telemetryPeriodMs`.
 */
void Car::sendTelemetry(uint32_t nowMs) {
    if (!params_.telemetryEnabled) return;
    if (nowMs - lastTelemetryMs_ < params_.telemetryPeriodMs) return;
    lastTelemetryMs_ = nowMs;
    telemetry_.send(buildTelemetryFrame(nowMs));
}

/**
 * @brief Składa kompletną ramkę telemetrii na podstawie bieżącego stanu samochodu.
 * @param nowMs Aktualny czas systemowy [ms].
 * @return Wypełniona ramka `TelemetryFrame`.
 *
 * W prostych słowach:
 * Pakuje do jednej struktury czas, flagi jazdy, dane obu kamer, aktualny gaz, skręt,
 * odległość od przeszkody i etap zatrzymania.
 */
TelemetryFrame Car::buildTelemetryFrame(uint32_t nowMs) const {
    TelemetryFrame frame{};
    frame.timestampMs = nowMs;
    if (running_) frame.flags |= kFlagRunning;
    if (drive_.stopper().isActive()) frame.flags |= kFlagPatternActive;
    if (drive_.stopper().isStopped()) frame.flags |= kFlagStopped;

    const LineTracker::Snapshot& a = fusion_.snapshot(CameraSlot::A);
    frame.positionA         = a.position;
    frame.filteredPositionA = a.filteredPosition;
    frame.correlationA      = fusion_.correlation(CameraSlot::A);
    frame.brightnessA       = a.brightness;
    frame.crossingsA        = a.crossings;
    frame.validA            = a.valid ? 1 : 0;

    const LineTracker::Snapshot& b = fusion_.snapshot(CameraSlot::B);
    frame.positionB         = b.position;
    frame.filteredPositionB = b.filteredPosition;
    frame.correlationB      = fusion_.correlation(CameraSlot::B);
    frame.brightnessB       = b.brightness;
    frame.crossingsB        = b.crossings;
    frame.validB            = b.valid ? 1 : 0;

    frame.throttle   = drive_.output().throttle;
    frame.steering   = drive_.output().steering;
    frame.distanceMm = lastDistanceMm_;
    frame.stopStage  = static_cast<uint8_t>(drive_.stopper().stage());
    return frame;
}

} // namespace kitty
