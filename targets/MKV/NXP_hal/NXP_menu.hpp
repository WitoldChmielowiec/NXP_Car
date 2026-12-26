/**
 * @file NXP_menu.hpp
 * @brief Deklaracja klasy `NXP_Menu` — menu konfiguracyjnego na 4-cyfrowym wyświetlaczu 7-segmentowym.
 *
 * W prostych słowach:
 * To jest „ekranik startowy” samochodu. Dzięki niemu przed włożeniem bolidu na tor
 * możesz czterema przyciskami ustawić prędkość, czułość skrętu, parametry PID czy
 * włączyć/wyłączyć zatrzymywanie na wzorcu — bez podłączania laptopa i ponownego
 * wgrywania programu.
 */

#include "HALina_buttons.hpp"
#include "HALina_switches.hpp"
#include "NXP_display.hpp"
#include "NXP_motor.hpp"
#include "NXP_Params.hpp"

#include <algorithms/camera.hpp>
#include <algorithms/motor.hpp>

#include <cstdint>
#include <iomanip>
#include <sstream>

#pragma once

/**
 * @class NXP_Menu
 * @brief Obsługuje nawigację po stronach parametrów, edycję wartości oraz uruchomienie przejazdu.
 *
 * W prostych słowach:
 * Dopóki nie naciśniesz przycisku RUN (lub nie wystartujesz auta komendą `r` przez UART),
 * samochód stoi w miejscu i pozwala przeglądać oraz zmieniać ustawienia w `NXP_Params`.
 * Po starcie menu wyłącza się i gasi wyświetlacz, żeby nie marnować czasu procesora
 * podczas wyścigu.
 */
class NXP_Menu {
  private:
    bool initialized = false; ///< Flaga oznaczająca zakończenie `init()`.

    halina::Buttons&  buttons;      ///< Cztery przyciski sterujące (aktywne stanem niskim).
    halina::Switches& switches;     ///< Przełączniki DIP (przekazane do klasy, obecnie nieużywane).
    NXP_Display&      display;      ///< 4-cyfrowy wyświetlacz 7-segmentowy.
    NXP_Motors&       motors;       ///< Sterownik obu silników (do załączenia napędu przy starcie).
    Differential&     differential; ///< Dyferencjał (do aktualizacji wzmocnień PID w locie).
    Algorithm&        algorithm;    ///< Algorytm kamery (do czyszczenia flag i startu stopera blokady).
    NXP_Params&       params;       ///< Wspólny kontener strojalnych parametrów.
    NXP_PIT&          cameraPit;    ///< Timer `PIT0` (potrzebny do natychmiastowej zmiany częstotliwości kamery).

    bool menuTrigger = false; ///< Gdy `true`, menu zostało trwale zamknięte — trwa jazda.

    /**
     * @enum MenuPage
     * @brief Lista wszystkich stron menu (indeksy 0..20).
     *
     * @warning W `NXP_menu.cpp` warunek zawijania to `> 19`, przez co ostatnia strona
     *          `PAGE_0RPM` (indeks 20) nie jest osiągalna z przycisku.
     */
    enum MenuPage { 
        PAGE_STARTRPM,            ///< 0: Bazowa prędkość na prostej (`startRPM`).
        PAGE_ENABLE_UART,         ///< 1: Włączenie/wyłączenie komend RX na UART0.
        PAGE_CORR,                ///< 2: Próg korelacji Pearsona wzorca.
        PAGE_PATTERN_TIMEOUT,     ///< 3: Czas blokady detekcji wzorca po starcie [ms].
        PAGE_PATTERN_STOP_ENABLE, ///< 4: Zatrzymywanie po wykryciu wzorca (`ON`/`OFF`).
        PAGE_SERVODIV,            ///< 5: Dzielnik wychylenia serwa (`servoDivider`).
        PAGE_SERVOALPHA,          ///< 6: Filtr EMA pozycji z kamery (`algorithmFilterAlpha`).
        PAGE_PID_KP,              ///< 7: Wzmocnienie proporcjonalne Kp silników.
        PAGE_PID_KI,              ///< 8: Wzmocnienie całkujące Ki silników.
        PAGE_BRAKE_ALL,           ///< 9: Dzielnik hamowania obu kół w zakręcie.
        PAGE_BRAKE_ONE,           ///< 10: Dzielnik różnicowania kół w zakręcie.
        PAGE_BRAKE_CLAMP,         ///< 11: Minimalny mnożnik prędkości w zakręcie.
        PAGE_RPMOFFSET,           ///< 12: Maksymalna redukcja obrotów wewnętrznego koła [RPM].
        PAGE_DIFFCLAMP,           ///< 13: Minimalny mnożnik dyferencjału.
        PAGE_CROSSCUT,            ///< 14: Margines pikseli wycinanych z boków dla `findCrossings`.
        PAGE_BRIGHTNESSALPHA,     ///< 15: Współczynnik EMA długookresowej jasności.
        PAGE_CROSSING_MULT,       ///< 16: Mnożnik progu jasności dla detekcji przejść.
        PAGE_CROSSINGALPHA,       ///< 17: Współczynnik czasowego filtra klatki dla przejść/wzorca.
        PAGE_CAMFREQ,             ///< 18: Częstotliwość `PIT0` kamery [kHz].
        PAGE_ALGORITHM_OFFSET,    ///< 19: Stałe przesunięcie korygujące pozycję linii.
        PAGE_0RPM                 ///< 20: Tryb testowy (`TEST` — wyłącza silniki; obecnie niedostępny).
    };

    /**
     * @enum MenuButton
     * @brief Mapowanie indeksów tablicy przycisków na role w menu.
     */
    enum MenuButton { BUTTON_PAGE, BUTTON_VALUE_PLUS, BUTTON_VALUE_MINUS, BUTTON_RUN };

    MenuPage currentMenuPage = PAGE_STARTRPM; ///< Aktualnie wyświetlana strona menu.

    int      menuLabelTimer      = 0;   ///< Znacznik czasu pokazania nazwy strony [ms].
    uint32_t menuLabelShowTimeMs = 800; ///< Jak długo wyświetlana jest nazwa strony po jej przełączeniu [ms].

    int      menuDebounceTimer  = 0;   ///< Znacznik czasu ostatniego naciśnięcia przycisku [ms].
    uint32_t menuDebounceTimeMs = 175; ///< Minimalna przerwa między kolejnymi reakcjami na przycisk [ms].

  public:
    /**
     * @brief Konstruktor menu pokładowego.
     *
     * W prostych słowach:
     * Podpina menu do przycisków, wyświetlacza, parametrów oraz podzespołów auta,
     * które ma zmieniać lub uruchamiać.
     */
    NXP_Menu(halina::Buttons& buttons, halina::Switches& switches, NXP_Display& display, NXP_Motors& motors, Differential& differential, Algorithm& algorithm, NXP_Params& params, NXP_PIT& cameraPit) :
        buttons(buttons), switches(switches), display(display), motors(motors), differential(differential), algorithm(algorithm), params(params), cameraPit(cameraPit) {}

    /**
     * @brief Inicjalizuje przyciski i wypisuje powitalny napis `HEJA` na wyświetlaczu.
     *
     * W prostych słowach:
     * Przygotowuje ekran i klawisze zaraz po włączeniu zasilania.
     */
    void init() {
        buttons.init();
        display.print("HEJA");
        initialized = true;
    }

    /**
     * @brief Główna funkcja obsługi menu — powinna być wywoływana w pętli głównej.
     * @param currentMillis Aktualny czas systemowy [ms].
     * @return `true`, jeśli menu jest aktywne (auto nie powinno jeszcze jechać); `false` po starcie biegu.
     *
     * W prostych słowach:
     * Sprawdza przyciski, odświeża ekran 7-segmentowy i albo zmienia ustawienia, albo
     * rozpoczyna wyścig po wciśnięciu przycisku RUN.
     */
    bool proc(uint32_t currentMillis);

    /**
     * @brief Uruchamia procedurę startu wyścigu z 3-sekundowym opóźnieniem.
     * @param currentMillis Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * Daje ci 3 sekundy na zabranie ręki znad bolidu, zeruje flagi wzorca, włącza silniki,
     * zamyka menu i gasi wyświetlacz.
     */
    void startRace(uint32_t currentMillis);

    /** @brief Zwraca `true`, jeśli menu zostało już wyłączone i trwa przejazd. */
    bool isTriggeredOff() { return menuTrigger; }

    /**
     * @brief Wymusza stan zamknięcia/otwarcia menu (używane m.in. przy starcie z UART).
     * @param state `true` zamyka menu, blokuje mostek H do chwili wywołania `startRace()` i włącza wyświetlacz.
     *
     * W prostych słowach:
     * Pomocnicza metoda pozwalająca zdalnie (np. przez Bluetooth/UART) zamknąć menu.
     */
    void setTriggeredOff(bool state) {
        menuTrigger = state;
        motors.block();
        display.enable();
    }
};