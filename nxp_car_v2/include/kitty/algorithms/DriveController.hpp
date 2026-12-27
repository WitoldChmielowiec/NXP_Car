/**
 * @file DriveController.hpp
 * @brief Deklaracja klasy `DriveController` — sterowanie silnikiem i serwem na podstawie wyniku kamer.
 *
 * W prostych słowach:
 * Ten plik opisuje „kierowcę od gazu i kierownicy” nowego samochodu. Zamienia dane
 * z kamer na moc silnika i kąt skrętu serwa, zwalnia w zakrętach, płynnie zmienia
 * gaz oraz uruchamia dwuetapowe zatrzymanie po wzorcu lub przed przeszkodą.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/ObstacleStopper.hpp"

#include <cstdint>

namespace kitty {

/**
 * @class DriveController
 * @brief Zamienia połączony wynik kamer na moc silnika i pozycję serwa kierownicy.
 *
 * W prostych słowach:
 * Zastępuje dawną klasę `Differential`: nowy samochód ma jeden silnik szczotkowy
 * (bez enkodera) i serwo kierownicy, więc dawny elektroniczny dyferencjał i pętle PID
 * enkoderów zniknęły. Zostały tylko: zwalnianie w zakrętach, skręcanie, płynna rampa
 * gazu oraz sekwencja zatrzymania po wzorcu lub przed przeszkodą.
 */
class DriveController {
public:
    /**
     * @struct Output
     * @brief Wynik sterowania wysyłany do silnika i serwa w danym kroku.
     *
     * W prostych słowach:
     * Trzy liczby mówiące, jak mocno pchnąć silnik, jak ustawić koła i czy auto już stoi na stałe.
     */
    struct Output {
        float throttle = 0.0f; ///< Moc silnika w zakresie [-1..+1].
        float steering = 0.0f; ///< Pozycja serwa w zakresie [-1..+1].
        bool  stopped  = false;///< `true`, gdy stopper osiągnął końcowe zatrzymanie.
    };

    /**
     * @brief Konstruktor sterownika napędu.
     * @param params Referencja do wspólnej konfiguracji parametrów.
     *
     * W prostych słowach:
     * Podłącza wspólne ustawienia i tworzy wewnętrzny mechanizm zatrzymania `ObstacleStopper`.
     */
    explicit DriveController(const Params& params);

    /**
     * @brief Zeruje stan sterownika i mechanizmu zatrzymania przed nowym przejazdem.
     * @param nowMs Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * Ustawia gaz na zero i zapamiętuje czas startu, żeby pierwsza rampa gazu liczyła się poprawnie.
     */
    void reset(uint32_t nowMs);

    /**
     * @brief Wykonuje jeden krok sterowania.
     * @param fusion Bieżący połączony wynik z kamer.
     * @param distanceMm Zmierzona odległość do przeszkody [mm]; może wynosić `IUltrasonic::kNoEcho`, gdy brak czujnika.
     * @param nowMs Aktualny czas systemowy [ms].
     * @return Nowy wynik sterowania (`Output`) z gazem, skrętem i flagą pełnego stopu.
     *
     * W prostych słowach:
     * Wołane raz na cykl pętli głównej: liczy docelowy gaz (z uwzględnieniem wzorca,
     * przeszkody i zakrętów), wygładza zmiany gazu w czasie i wylicza kąt skrętu kół.
     */
    Output update(const FusionOutput& fusion, uint16_t distanceMm, uint32_t nowMs);

    /** @brief Zwraca ostatnio wyliczony wynik sterowania. */
    const Output& output() const { return output_; }
    /** @brief Zwraca referencję do mechanizmu zatrzymania przed przeszkodą. */
    ObstacleStopper& stopper() { return stopper_; }
    /** @brief Zwraca stałą referencję do mechanizmu zatrzymania przed przeszkodą. */
    const ObstacleStopper& stopper() const { return stopper_; }

private:
    /**
     * @brief Wylicza pozycję serwa kierownicy na podstawie pozycji toru z kamer.
     * @param fusion Bieżący połączony wynik z kamer.
     * @return Pozycja serwa w zakresie [-1..+1].
     *
     * W prostych słowach:
     * Im dalej środek toru jest od osi auta, tym mocniej skręca koła, a wynik jest
     * przycinany do bezpiecznego zakresu serwa i korygowany `steeringTrim`.
     */
    float computeSteering(const FusionOutput& fusion) const;
    /**
     * @brief Wylicza docelową moc silnika na podstawie wzorca, przeszkody i ostrości zakrętu.
     * @param fusion Bieżący połączony wynik z kamer.
     * @param distanceMm Zmierzona odległość do przeszkody [mm].
     * @param nowMs Aktualny czas systemowy [ms].
     * @return Docelowa moc silnika przed wygładzeniem rampy.
     *
     * W prostych słowach:
     * Najpierw obsługuje wzorzec i sekwencję zatrzymania (wolny dojazd lub stop).
     * Bez danych z kamery nie jedzie w ciemno, a w zakręcie zmniejsza gaz proporcjonalnie do odchyłki toru.
     */
    float computeTargetThrottle(const FusionOutput& fusion, uint16_t distanceMm, uint32_t nowMs);

    const Params&   params_;                ///< Referencja do wspólnej konfiguracji parametrów.
    ObstacleStopper stopper_;               ///< Mechanizm dwuetapowego zatrzymania przed przeszkodą.
    Output          output_{};              ///< Ostatnio wyliczony wynik sterowania.
    float           currentThrottle_ = 0.0f; ///< Bieżąca moc silnika po wygładzeniu rampą [−1..+1].
    uint32_t        lastUpdateMs_    = 0;    ///< Znacznik czasu poprzedniego kroku sterowania [ms].
};

} // namespace kitty
