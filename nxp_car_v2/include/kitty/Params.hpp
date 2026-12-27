/**
 * @file Params.hpp
 * @brief Centralny zestaw wszystkich regulowanych parametrów jazdy, kamery, wzorca i komunikacji.
 *
 * W prostych słowach:
 * To jest „panel ustawień” całego nowego samochodu zebrany w jednym miejscu. Wszystkie
 * pokrętła — prędkość, sposób skręcania, filtry kamery, próg rozpoznawania wzorca czy
 * częstotliwość telemetrii — trzymane są właśnie tutaj. Menu na wyświetlaczu oraz komendy
 * z UART zmieniają te pola, a zmiany działają od następnego cyklu sterowania.
 */

#pragma once

#include "kitty/Types.hpp"

#include <cstdint>

namespace kitty {

/**
 * @struct Params
 * @brief Przechowuje aktualne nastawy samochodu i pozwala przywrócić wartości domyślne.
 *
 * W prostych słowach:
 * Każdy moduł dostaje referencję do jednej wspólnej instancji `Params`. Dzięki temu
 * poprawka zrobiona przyciskiem albo przez UART od razu dociera do wszystkich układów.
 * Metoda `resetToDefaults()` przywraca ustawienia zapisane w kodzie na stałe.
 */
struct Params {
    // ---- Napęd (pojedynczy silnik szczotkowy, sterowanie bez sprzężenia zwrotnego) ----
    float    targetThrottle     = 0.60f;  ///< Docelowe wypełnienie PWM na prostej [0..1].
    float    creepThrottle      = 0.25f;  ///< Powolne wypełnienie podczas zwalniania po wzorcu lub podjeżdżania do przeszkody [0..1].
    float    cornerSpeedGain    = 0.012f; ///< Spadek wypełnienia na każdy piksel odchyłki od środka |pozycja toru|.
    float    minCornerFactor    = 0.55f;  ///< Dolna granica współczynnika zwalniania w zakręcie.
    float    throttleRampPerSec = 2.0f;   ///< Maksymalna zmiana wypełnienia na sekundę [1/s].

    // ---- Kierownica (serwo, pozycja znormalizowana -1..+1) ----
    float    servoDivider  = 19.0f; ///< Większa wartość = łagodniejsze skręcanie: skręt = -(pozycja / servoDivider).
    float    steeringTrim  = 0.0f;  ///< Stałe przesunięcie kierownicy (kompensuje montaż serwa i mechaniki).
    float    steeringGain  = 1.0f;  ///< Dodatkowy mnożnik nakładany na wynik skręcania.

    // ---- Śledzenie linii (strojenie osobno dla każdej kamery) ----
    float    lineFilterAlpha         = 0.7f;              ///< Współczynnik EMA filtrujący pozycję linii.
    float    lineOffset[kCameraCount] = {1.7f, 0.0f};     ///< Przesunięcie montażowe dodawane/odejmowane dla każdej kamery.
    float    brightnessMeanAlpha     = 0.3f;              ///< Współczynnik EMA długookresowej średniej jasności.
    float    frameFilterAlpha        = 0.5f;              ///< Współczynnik EMA filtru nakładanego piksel po pikselu na klatkę.
    float    crossingsBrightnessMultiplier = 1.0f;        ///< Próg jasności = średnia jasność * mnożnik.
    uint8_t  crossingsCut            = 0;                 ///< Liczba pikseli ignorowanych po obu stronach przy detekcji przejść.

    // ---- Detekcja wzorca (strefa stopu / linia mety) ----
    float    patternCorrelationThreshold = 0.58f; ///< Minimalna korelacja Pearsona [0..1].
    uint32_t patternDetectTimeoutMs      = 1500;  ///< Przez ile milisekund po starcie detekcja wzorca jest wyłączona [ms].
    uint8_t  patternMinCrossings         = 5;     ///< Minimalna liczba przejść ciemne<->jasne w klatce potrzebna do dopasowania wzorca.
    bool     patternStopEnabled          = true;  ///< Główny przełącznik zatrzymywania po wykryciu wzorca.

    // ---- Zatrzymywanie przed przeszkodą (opcjonalny czujnik HC-SR04) ----
    uint16_t slowDownDistanceMm = 400;  ///< Odległość, poniżej której preferowane jest powolne podjeżdżanie [mm].
    uint16_t stopDistanceMm     = 150;  ///< Docelowa odległość końcowego zatrzymania [mm].
    uint32_t slowdownMs         = 800;  ///< Czas spędzony w etapie zwalniania przed przejściem do powolnego podjazdu [ms].
    uint32_t creepTimeoutMs     = 3000; ///< Po ilu milisekundach bez echa zrezygnować z podjeżdżania i się zatrzymać [ms].

    // ---- Kamery ----
    CameraAxis cameraAxis[kCameraCount]    = {CameraAxis::Horizontal, CameraAxis::Vertical}; ///< Rola każdej kamery; domyślnie A = pozioma (śledzenie linii), B = pionowa — zamień po potwierdzeniu montażu.
    /// Flaga włączenia każdej z kamer (osobno dla A i B).
    bool       cameraEnabled[kCameraCount] = {true, true};

    // ---- Komunikacja ----
    bool     uartEnabled       = true;  ///< Zezwala na przyjmowanie komend strojenia i sterowania przez UART.
    bool     telemetryEnabled  = true;  ///< Wysyłanie binarnych ramek telemetrii.
    uint32_t telemetryPeriodMs = 20;    ///< Okres wysyłania telemetrii [ms].

    /**
     * @brief Przywraca wszystkie parametry do wartości domyślnych z kodu.
     *
     * W prostych słowach:
     * Tworzy na nowo domyślny zestaw ustawień, tak jakby samochód dopiero się włączył.
     */
    void resetToDefaults() {
        *this = Params{};
    }
};

} // namespace kitty
