/**
 * @file motor.hpp
 * @brief Deklaracja klasy `Differential` — sterowanie napędem, dyferencjałem i zatrzymaniem przed przeszkodą.
 *
 * W prostych słowach:
 * Ten plik opisuje „kierowcę od gazu i hamulca”. Na podstawie tego, jak ostry jest zakręt
 * (pozycja linii z kamery), jak szybko kręcą się koła (enkodery) oraz jak daleko jest
 * przeszkoda (czujnik HC-SR04), decyduje ile mocy podać na lewy i prawy silnik.
 */

#pragma once
#include "NXP_encoder.hpp"
#include "NXP_Params.hpp"
#include "pid.hpp"

#include <utility>

/**
 * @class Differential
 * @brief Elektroniczny mechanizm różnicowy z pętlą PID prędkości kół oraz dwuetapowym zatrzymaniem.
 *
 * W prostych słowach:
 * Podczas normalnej jazdy zwalnia w zakrętach i spowalnia wewnętrzne koło, żeby auto
 * łatwiej wchodziło w łuki. Gdy kamera rozpozna wzorzec stopu, przełącza się na tryb
 * spokojnego dojazdu i zatrzymuje bolid w bezpiecznej odległości od przeszkody.
 */
class Differential {
    int   position;        ///< Historyczne pole pozycji (nieużywane w obecnej wersji `proc()`).
    float leftMotorPower;  ///< Wyliczona moc dla lewego silnika (przed podaniem na `NXP_Motors`).
    float rightMotorPower; ///< Wyliczona moc dla prawego silnika (przed podaniem na `NXP_Motors`).

    uint32_t setLeftMotorRPM;  ///< Docelowe obroty lewego koła [RPM].
    uint32_t setRightMotorRPM; ///< Docelowe obroty prawego koła [RPM].

    NXP_Encoder& encoderLeft;  ///< Referencja do lewego enkodera.
    NXP_Encoder& encoderRight; ///< Referencja do prawego enkodera.

    NXP_Params& params; ///< Referencja do centralnej konfiguracji parametrów.

    uint16_t klzDistance = 0; ///< Historyczny dystans odbierany z dawnej płytki KLZ po UART4 (nieużywany).

    float brakeComponent = 0; ///< Współczynnik wspólnego hamowania obu kół w zakręcie.

    uint32_t patternDetectedMillis = 0; ///< Znacznik czasu wykrycia wzorca lub przejścia do trybu stopu [ms].
    uint32_t patternRpm =  0;           ///< Bieżąca prędkość podczas rampy zwalniania po wzorcu [RPM].
    bool slowedDown = false;            ///< Flaga oznaczająca zakończenie etapu zwalniania do 450 RPM.
    //bool     patternSetRPM         = false;

    // Kp     Ki     Kd     maxValue
    PID pidLeft  = PID(params.getPidKp(), params.getPidKi(), params.getPidKd(), 1.0f);  ///< Regulator prędkości lewego koła.
    PID pidRight = PID(params.getPidKp(), params.getPidKi(), params.getPidKd(), 1.0f); ///< Regulator prędkości prawego koła.

    bool patternDetected = false; ///< Czy wykryto wzorzec uruchamiający procedurę zatrzymania.

    bool     emergencyBrake      = false; ///< Flaga awaryjnego odcięcia mocy powyżej 5000 RPM.
    uint32_t emergencyBrakeTimer = 0;     ///< Czas wyzwolenia hamowania awaryjnego [ms].

    bool obstacleFinalBrake = false; ///< Historyczna flaga końcowego hamowania przed przeszkodą.


    /// Regulator PID używany w drugim etapie zatrzymywania (utrzymywanie odległości z HC-SR04).
    /// W prostych słowach: działa jak asystent parkowania, który delikatnie podjeżdża lub cofa,
    /// aby stanąć w idealnej odległości przed przeszkodą.
    PID distancePID = PID(
        0.015f,   // Kp — szybciej reaguje
        0.0002f,  // Ki — lekka korekta
        0.012f    // Kd — tłumienie
    );

    uint32_t maxPowerTimer  = 0;     ///< Start odliczania zabezpieczenia wysokiej mocy w trybie dystansu [ms].
    bool     maxPowerActive = false; ///< Czy obecnie aktywne jest odliczanie limitu wysokiej mocy.

    uint32_t stableTimer  = 0;     ///< Start odliczania stabilnego utrzymania w strefie martwej [ms].
    bool     stableActive = false; ///< Czy auto znajduje się obecnie w strefie martwej ±10 mm od celu.

    bool finalStopDone      = false; ///< Czy zakończono pełne zatrzymanie (auto stoi i nie jedzie dalej).
    bool distanceModeActive = false; ///< Czy aktywny jest tryb dojazdu z użyciem `distancePID` (serwo prostowane do 0).

  public:
    /**
     * @brief Konstruktor klasy `Differential`.
     *
     * W prostych słowach:
     * Łączy sterownik napędu z oboma enkoderami i wspólnymi ustawieniami `NXP_Params`.
     */
    Differential(NXP_Encoder& encoderLeft, NXP_Encoder& encoderRight, NXP_Params& params);

    /**
     * @brief Główna metoda sterująca — wylicza moc dla lewego i prawego silnika.
     * @param position Wyznaczona odchyłka linii z kamery.
     * @param currentMillis Aktualny czas systemowy [ms].
     * @param sr04Distance Aktualna odległość z czujnika HC-SR04 [mm].
     *
     * W prostych słowach:
     * Wywoływana co klatkę kamery podczas jazdy. Decyduje, czy auto ma normalnie się
     * ścigać, płynnie zwalniać po wzorcu, parkować przed przeszkodą czy już całkowicie stanąć.
     */
    void proc(float position, uint32_t currentMillis, uint16_t sr04Distance);

    /** @brief Zwraca aktualnie wyliczoną moc lewego silnika. */
    float getLeft();
    /** @brief Zwraca aktualnie wyliczoną moc prawego silnika. */
    float getRight();

    /** @brief Zwraca referencję do regulatora PID lewego koła (do zmiany nastaw na żywo). */
    PID& getLeftPID() { return pidLeft; }
    /** @brief Zwraca referencję do regulatora PID prawego koła (do zmiany nastaw na żywo). */
    PID& getRightPID() { return pidRight; }

    /** @brief Zapisuje dystans z dawnej płytki KLZ (historyczne API dla `UART4`). */
    void     setKlzDistance(uint16_t distance) { klzDistance = distance; }
    /** @brief Zwraca ostatni zapisany dystans z dawnej płytki KLZ. */
    uint16_t getKlzDistance() { return klzDistance; }

    /** @brief Ustawia flagę wykrycia wzorca uruchamiającą procedurę zwalniania i stopu. */
    void setPatternDetected(bool detected) { patternDetected = detected; }

    /**
     * @brief Zeruje podstawowe flagi zdarzeń (wzorzec, hamowanie przeszkody, hamowanie awaryjne).
     *
     * W prostych słowach:
     * Przygotowuje napęd do czystego startu kolejnego przejazdu.
     */
    void clearAllFlags() {
        patternDetected    = false;
        obstacleFinalBrake = false;
        emergencyBrake     = false;
    }

    /** @brief Zwraca `true`, gdy trwa drugi etap zatrzymywania na czujnik odległości HC-SR04. */
    bool isDistanceModeActive() const { return distanceModeActive; }

    /** @brief Zwraca `true`, gdy samochód zakończył zatrzymanie i powinien pozostać nieruchomy. */
    bool isFinalStopDone() const { return finalStopDone; }
};
