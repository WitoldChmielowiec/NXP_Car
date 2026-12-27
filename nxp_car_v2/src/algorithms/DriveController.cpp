/**
 * @file DriveController.cpp
 * @brief Implementacja sterowania gazem i serwem kierownicy na podstawie wyniku kamer i czujnika odległości.
 *
 * W prostych słowach:
 * Ten plik wylicza, jak mocno kręcić silnikiem i jak ustawić koła. Bierze wynik
 * z kamer, uruchamia sekwencję zatrzymania po wzorcu lub przed przeszkodą, zwalnia
 * w zakrętach i płynnie zmienia gaz, żeby auto nie szarpało przy ruszaniu i hamowaniu.
 */

#include "kitty/algorithms/DriveController.hpp"

#include <algorithm>
#include <cmath>

namespace kitty {

/**
 * @brief Konstruktor sterownika napędu.
 * @param params Referencja do wspólnej konfiguracji parametrów.
 *
 * W prostych słowach:
 * Podłącza wspólne ustawienia i tworzy mechanizm zatrzymania `ObstacleStopper`.
 */
DriveController::DriveController(const Params& params)
    : params_(params), stopper_(params) {}

/**
 * @brief Zeruje stan sterownika i mechanizmu zatrzymania przed nowym przejazdem.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Kasuje wynik sterowania, ustawia bieżący gaz na zero i zapamiętuje czas startu
 * do liczenia pierwszej rampy gazu.
 */
void DriveController::reset(uint32_t nowMs) {
    stopper_.reset();
    output_          = Output{};
    currentThrottle_ = 0.0f;
    lastUpdateMs_    = nowMs;
}

/**
 * @brief Wylicza pozycję serwa kierownicy na podstawie pozycji toru z kamer.
 * @param fusion Bieżący połączony wynik z kamer.
 * @return Pozycja serwa w zakresie [-1..+1].
 *
 * W prostych słowach:
 * Gdy nie ma toru albo auto już stoi, koła wracają do środka. W przeciwnym razie
 * skręt jest proporcjonalny do odchyłki od środka toru, korygowany wzmocnieniem
 * i trymowaniem oraz przycinany do zakresu serwa.
 */
float DriveController::computeSteering(const FusionOutput& fusion) const {
    if (!fusion.hasTrack || stopper_.isStopped()) return 0.0f;

    float steering = -(fusion.trackPosition / params_.servoDivider) * params_.steeringGain +
                     params_.steeringTrim;
    return std::clamp(steering, -1.0f, 1.0f);
}

/**
 * @brief Wylicza docelową moc silnika na podstawie wzorca, przeszkody i ostrości zakrętu.
 * @param fusion Bieżący połączony wynik z kamer.
 * @param distanceMm Zmierzona odległość do przeszkody [mm].
 * @param nowMs Aktualny czas systemowy [ms].
 * @return Docelowa moc silnika przed wygładzeniem rampą.
 *
 * W prostych słowach:
 * Zdarzenie wzorca uruchamia dwuetapowe zatrzymanie, które narzuca wolny dojazd
 * albo zero. Bez danych z kamery auto nie jedzie w ciemno, a w zakręcie gaz jest
 * zmniejszany proporcjonalnie do odległości toru od środka.
 */
float DriveController::computeTargetThrottle(const FusionOutput& fusion, uint16_t distanceMm,
                                             uint32_t nowMs) {
    // Zdarzenie wzorca rozpoczyna dwuetapową sekwencję zatrzymania.
    if (fusion.patternDetected && params_.patternStopEnabled) {
        stopper_.trigger(nowMs);
    }

    switch (stopper_.update(distanceMm, nowMs)) {
        case ObstacleStopper::Stage::Slowing:
        case ObstacleStopper::Stage::Creeping:
            return params_.creepThrottle;
        case ObstacleStopper::Stage::Stopped:
            return 0.0f;
        case ObstacleStopper::Stage::Inactive:
            break;
    }

    // Brak danych z kamery -> nie jedziemy w ciemno.
    if (!fusion.hasTrack) return 0.0f;

    // Zwalnianie w zakrętach: im dalej od środka toru, tym mniejsza moc silnika.
    const float absPosition = std::fabs(fusion.trackPosition);
    const float cornerFactor =
        std::clamp(1.0f - absPosition * params_.cornerSpeedGain, params_.minCornerFactor, 1.0f);
    return params_.targetThrottle * cornerFactor;
}

/**
 * @brief Wykonuje jeden krok sterowania gazem i kierownicą.
 * @param fusion Bieżący połączony wynik z kamer.
 * @param distanceMm Zmierzona odległość do przeszkody [mm].
 * @param nowMs Aktualny czas systemowy [ms].
 * @return Nowy wynik sterowania (`Output`) z gazem, skrętem i flagą pełnego stopu.
 *
 * W prostych słowach:
 * Liczy docelowy gaz, płynnie zmienia bieżący gaz z ograniczoną prędkością zmiany
 * (na podstawie czasu od poprzedniego kroku), natychmiast zeruje go po końcowym stopie,
 * po czym wylicza skręt i zwraca gotowy wynik do silnika i serwa.
 */
DriveController::Output DriveController::update(const FusionOutput& fusion, uint16_t distanceMm,
                                                uint32_t nowMs) {
    const float desired = computeTargetThrottle(fusion, distanceMm, nowMs);

    float dt = 0.0f;
    if (nowMs >= lastUpdateMs_) {
        dt = static_cast<float>(nowMs - lastUpdateMs_) / 1000.0f;
    }
    dt = std::clamp(dt, 0.0f, 0.1f);
    lastUpdateMs_ = nowMs;

    // Rampa gazu; końcowy stop natychmiast odcina silnik.
    const float maxStep = params_.throttleRampPerSec * dt;
    if (desired > currentThrottle_) {
        currentThrottle_ = std::min(desired, currentThrottle_ + maxStep);
    } else {
        currentThrottle_ = std::max(desired, currentThrottle_ - maxStep);
    }
    if (stopper_.isStopped()) currentThrottle_ = 0.0f;

    output_.throttle = std::clamp(currentThrottle_, -1.0f, 1.0f);
    output_.steering = computeSteering(fusion);
    output_.stopped  = stopper_.isStopped();
    return output_;
}

} // namespace kitty
