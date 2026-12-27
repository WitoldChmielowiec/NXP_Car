/**
 * @file Ultrasonic.hpp
 * @brief Nagłówek sterownika ultradźwiękowego czujnika odległości HC-SR04 dla RT1062.
 *
 * W prostych słowach:
 * To jest „radar” autka. Czujnik wysyła ultradźwiękowy pisk z pinu TRIG i mierzy,
 * po jakim czasie echo wróci na pin ECHO — na tej podstawie można policzyć odległość
 * od przeszkody. Na razie to zaślepka.
 */
#pragma once

#include "kitty/hal/IUltrasonic.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class Ultrasonic
 * @brief Czujnik ultradźwiękowy klasy HC-SR04. Zaślepka (STUB).
 *
 * W prostych słowach:
 * Przechowuje piny TRIG i ECHO oraz ostatni wynik pomiaru w milimetrach (albo `kNoEcho`,
 * gdy brak echa). Prawdziwe odmierzanie czasu impulsu dopiero powstanie.
 * @todo(hw) Impuls na GPIO TRIG + przerwanie na zbocze ECHO (znaczniki czasu GPT/QuadTimer),
 *       okresowe wyzwalanie z timera, a przy przekroczeniu czasu — `kNoEcho`.
 */
class Ultrasonic final : public IUltrasonic {
public:
    /**
     * @brief Konstruktor zapisujący piny TRIG i ECHO.
     * @param triggerPad Nazwa pinu wyjściowego TRIG czujnika.
     * @param echoPad Nazwa pinu wejściowego ECHO czujnika.
     *
     * W prostych słowach:
     * Zapamiętuje, do których nóżek podpięty jest czujnik.
     */
    Ultrasonic(const char* triggerPad, const char* echoPad);

    /** @brief Inicjalizuje czujnik: czyści wynik na `kNoEcho` i zeruje flagę gotowości. */
    void     init() override;
    /** @brief Sprawdza, czy dostępny jest nowy pomiar (lub timeout). */
    bool     isReady() const override;
    /**
     * @brief Zwraca ostatni pomiar odległości i kasuje flagę gotowości.
     * @return Odległość w milimetrach albo `kNoEcho` (0xFFFF), gdy zabrakło echa.
     */
    uint16_t getDistanceMm() override;

    /**
     * @brief Pomocnik symulacji na komputerze: publikuje nowy pomiar odległości.
     * @param distanceMm Zmierzona odległość w milimetrach.
     */
    void injectDistance(uint16_t distanceMm);

private:
    const char* triggerPad_;            ///< Nazwa pinu wyjściowego TRIG.
    const char* echoPad_;               ///< Nazwa pinu wejściowego ECHO.
    uint16_t    distanceMm_ = kNoEcho;  ///< Ostatni zmierzony dystans w mm (domyślnie `kNoEcho`).
    bool        ready_      = false;    ///< `true`, gdy dostępny jest nowy odczyt do pobrania.
};

} // namespace kitty::rt1062
