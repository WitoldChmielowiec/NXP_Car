/**
 * @file Car.hpp
 * @brief Deklaracja klasy `Car` — głównego koordynatora aplikacji samochodu „Kitty”.
 *
 * W prostych słowach:
 * To jest „mózg” całej aplikacji. Klasa łączy w sobie menu, obie kamery, sterowanie
 * napędem i kierownicą oraz telemetrię. `main()` bez przerwy wywołuje jej metodę `proc()`,
 * a ona decyduje, co w danym momencie powinno zrobić auto.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/DriveController.hpp"
#include "kitty/app/Menu.hpp"
#include "kitty/app/Telemetry.hpp"
#include "kitty/hal/IBoard.hpp"

#include <cstdint>

namespace kitty {

/**
 * @class Car
 * @brief Najwyższy poziom aplikacji: konfiguruje płytkę, obsługuje menu, kamery, jazdę i telemetrię.
 *
 * W prostych słowach:
 * `init()` przygotowuje sprzęt, a `proc()` jest wywoływane w nieskończonej pętli w `main()`:
 * 1. obsługuje menu (OLED) i sprawdza, czy poproszono o start,
 * 2. odczytuje obie kamery i przekazuje klatki do `CameraFusion`,
 * 3. podczas jazdy liczy sterowanie w `DriveController` i ustawia serwo oraz silnik,
 * 4. wysyła binarną telemetrię.
 */
class Car final : public CommandListener {
public:
    /**
     * @brief Konstruktor koordynatora samochodu.
     * @param board Referencja do płytki sprzętowej (przyciski, wyświetlacz, kamery, silnik, UART).
     *
     * W prostych słowach:
     * Podpina wszystkie podmoduły (`CameraFusion`, `DriveController`, `Menu`, `Telemetry`)
     * do wspólnych parametrów i sprzętu płytki.
     */
    explicit Car(IBoard& board);

    /**
     * @brief Inicjalizuje płytkę oraz wszystkie podmoduły (wywoływane raz po włączeniu zasilania).
     */
    void init();
    /**
     * @brief Główna pętla aplikacji — należy wywoływać ją bez przerwy z `main()`.
     */
    void proc();

    /**
     * @brief Rozpoczyna przejazd: zeruje stany, zamyka menu, włącza silnik i zapala diodę statusu.
     * @param nowMs Aktualny czas systemowy [ms].
     */
    void start(uint32_t nowMs);
    /**
     * @brief Zatrzymuje przejazd, wyłącza silnik, centruje serwo i gasi diodę statusu.
     */
    void stop();
    /**
     * @brief Przywraca parametry domyślne, resetuje algorytmy i ponownie włącza menu.
     */
    void reset();

    /** @brief Zwraca `true`, jeśli trwa przejazd. */
    bool          isRunning() const { return running_; }
    /** @brief Zwraca referencję do wspólnych parametrów (do odczytu i zmiany). */
    Params&       params() { return params_; }
    /** @brief Zwraca stałą referencję do wspólnych parametrów (tylko odczyt). */
    const Params& params() const { return params_; }
    /** @brief Zwraca stałą referencję do kontrolera jazdy (do podglądu w testach/telemetrii). */
    const DriveController& drive() const { return drive_; }
    /** @brief Zwraca stałą referencję do fuzji kamer (do podglądu w testach/telemetrii). */
    const CameraFusion&    fusion() const { return fusion_; }

    // CommandListener (komendy UART: 'r' / 's' / 'x')
    /** @brief Reakcja na komendę UART `'r'` — zgłasza prośbę startu (wykonywaną w `proc()`). */
    void onStartRequested() override;
    /** @brief Reakcja na komendę UART `'s'` — zgłasza prośbę zatrzymania (wykonywaną w `proc()`). */
    void onStopRequested() override;
    /** @brief Reakcja na komendę UART `'x'` — zgłasza prośbę resetu parametrów (wykonywaną w `proc()`). */
    void onResetRequested() override;

private:
    /**
     * @brief Odczytuje gotowe klatki z obu kamer i przekazuje je do `fusion_`.
     * @param nowMs Aktualny czas systemowy [ms].
     */
    void pollCameras(uint32_t nowMs);
    /**
     * @brief Odczytuje aktualny pomiar z czujnika ultradźwiękowego, jeśli jest gotowy.
     */
    void readDistance();
    /**
     * @brief Wysyła ramkę telemetrii, jeśli telemetria jest włączona i minął okres wysyłania.
     * @param nowMs Aktualny czas systemowy [ms].
     */
    void sendTelemetry(uint32_t nowMs);
    /**
     * @brief Składa kompletną ramkę telemetrii na podstawie bieżącego stanu samochodu.
     * @param nowMs Aktualny czas systemowy [ms].
     * @return Wypełniona ramka `TelemetryFrame` gotowa do wysłania.
     */
    TelemetryFrame buildTelemetryFrame(uint32_t nowMs) const;

    IBoard&         board_;     ///< Referencja do płytki sprzętowej.
    Params          params_{};  ///< Wspólne, konfigurowalne parametry samochodu.
    CameraFusion    fusion_;    ///< Fuzja danych z obu kamer liniowych.
    DriveController drive_;     ///< Kontroler obliczający moc silnika i kąt serwa.
    Menu            menu_;      ///< Menu konfiguracyjne na wyświetlaczu OLED.
    Telemetry       telemetry_; ///< Wysyłanie telemetrii i odbiór komend UART.

    bool     initialized_      = false;  ///< Czy `init()` zostało już wykonane.
    bool     running_          = false;  ///< Czy trwa przejazd.
    uint32_t raceStartMs_      = 0;      ///< Znacznik czasu rozpoczęcia bieżącego przejazdu [ms].
    uint32_t lastTelemetryMs_  = 0;      ///< Znacznik czasu ostatniej wysłanej ramki telemetrii [ms].
    uint16_t lastDistanceMm_   = 0xFFFF; ///< Ostatni pomiar odległości z czujnika [mm] (`0xFFFF` = brak echa).
    bool     pendingStart_     = false;  ///< Zalatchowana prośba startu z komendy UART.
    bool     pendingStop_      = false;  ///< Zalatchowana prośba zatrzymania z komendy UART.
    bool     pendingReset_     = false;  ///< Zalatchowana prośba resetu parametrów z komendy UART.
};

} // namespace kitty
