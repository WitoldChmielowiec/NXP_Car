/**
 * @file Ultrasonic.cpp
 * @brief Implementacja zaślepki sterownika czujnika ultradźwiękowego HC-SR04 dla RT1062.
 *
 * W prostych słowach:
 * Na razie zamiast prawdziwego pomiaru czasu echa klasa tylko przechowuje ostatni wynik
 * (domyślnie `kNoEcho`) i flagę gotowości, a w symulacji pozwala wstawić wynik ręcznie.
 */
#include "kitty/platform/rt1062/Ultrasonic.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zapisuje piny TRIG i ECHO.
 * @param triggerPad Nazwa pinu wyjściowego TRIG.
 * @param echoPad Nazwa pinu wejściowego ECHO.
 */
Ultrasonic::Ultrasonic(const char* triggerPad, const char* echoPad)
    : triggerPad_(triggerPad), echoPad_(echoPad) {}

/**
 * @brief Inicjalizuje czujnik ultradźwiękowy.
 *
 * W prostych słowach:
 * Ustawia brak wyniku (`kNoEcho`) i zeruje flagę gotowości.
 * @todo(hw) Skonfigurować TRIG jako wyjście, ECHO jako przerwanie na zbocze (znaczniki czasu
 *       GPT/QuadTimer), okresowy timer wyzwalający oraz timeout → `kNoEcho`.
 */
void Ultrasonic::init() {
    // TODO(hw): skonfigurować wyjście TRIG i przerwanie na zbocze ECHO (znaczniki czasu GPT/QuadTimer),
    //           okresowy timer wyzwalający, timeout -> kNoEcho.
    distanceMm_ = kNoEcho;
    ready_      = false;
}

/**
 * @brief Sprawdza, czy dostępny jest nowy pomiar (lub timeout).
 * @return `true`, jeśli jest nowy wynik do pobrania.
 */
bool Ultrasonic::isReady() const {
    return ready_;
}

/**
 * @brief Zwraca ostatni zmierzony dystans i kasuje flagę gotowości.
 * @return Odległość w milimetrach albo `kNoEcho`, gdy zabrakło echa.
 */
uint16_t Ultrasonic::getDistanceMm() {
    ready_ = false;
    return distanceMm_;
}

/**
 * @brief Publikuje nowy pomiar odległości (pomocnik symulacji/testów).
 * @param distanceMm Zmierzona odległość w milimetrach.
 *
 * W prostych słowach:
 * Udaje, że czujnik właśnie skończył pomiar, i ustawia flagę gotowości.
 */
void Ultrasonic::injectDistance(uint16_t distanceMm) {
    distanceMm_ = distanceMm;
    ready_      = true;
}

} // namespace kitty::rt1062
