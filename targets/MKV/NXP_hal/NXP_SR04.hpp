/**
 * @file NXP_SR04.hpp
 * @brief Nagłówek sterownika ultradźwiękowego czujnika odległości HC-SR04 dla MKV58F24.
 *
 * Wykorzystuje dwa piny GPIO (`Trigger` oraz `Echo` z przerwaniem na oba zbocza)
 * oraz kanał timera `NXP_PIT` pracujący z częstotliwością 100 kHz (rozdzielczość 10 µs)
 * do wyzwalania pomiaru i mierzenia czasu powrotu echa.
 *
 * W prostych słowach:
 * To jest „radar” w naszym autku NXP Cup. Wysyła krótki ultradźwiękowy pisk i liczy,
 * po ilu dziesiątkach mikrosekund dźwięk odbije się od przeszkody i wróci — na tej
 * podstawie oblicza odległość w milimetrach.
 */
#pragma once

#include "NXP_gpio.hpp"
#include "NXP_PIT.hpp"


/**
 * @class NXP_SR04
 * @brief Nieblokujący sterownik pojedynczego czujnika ultradźwiękowego HC-SR04.
 *
 * W prostych słowach:
 * Działa w tle na przerwaniach — sam wysyła impuls wyzwalający co 50 ms, mierzy długość
 * impulsu `ECHO` i zapisuje gotowy wynik w milimetrach, żeby pętla główna nie musiała
 * czekać na odbicie dźwięku.
 *
 * @warning Klasa przechowuje pojedynczy wskaźnik statyczny `instance`, dlatego w jednym
 * czasie obsługuje tylko jedną instancję czujnika HC-SR04.
 */
class NXP_SR04 {
public:
    /**
     * @brief Konstruktor przypisujący piny Trigger/Echo oraz kanał timera PIT.
     * @param trigger Pin wyjściowy GPIO sterujący wejściem TRIG czujnika.
     * @param echo Pin wejściowy GPIO z obsługą przerwań podłączony do ECHO.
     * @param pitChannel Kanał timera PIT konfigurowany na 100 kHz (krok 10 µs).
     *
     * W prostych słowach:
     * Zapamiętuje, do których nóżek podpięty jest czujnik i który timer będzie odmierzał czas.
     */
    NXP_SR04(NXP_GPIO trigger,
             NXP_GPIO echo,
             NXP_PIT::CHANNEL pitChannel);

    /**
     * @brief Rejestruje bieżący obiekt jako aktywną instancję i inicjalizuje GPIO oraz PIT.
     *
     * W prostych słowach:
     * Uruchamia piny czujnika (TRIG zaczyna w stanie niskim) oraz włącza odmierzanie czasu.
     */
    void init();

    /**
     * @brief Funkcja wywoływana co 10 µs z przerwania PIT (sterowanie TRIG i timeout echa).
     *
     * W prostych słowach:
     * Tyka jak zegar co 10 mikrosekund: pilnuje odstępu między pomiarami, wystawia krótki
     * impuls startowy na TRIG i wykrywa sytuację, gdy echo nie wraca zbyt długo.
     */
    void pitHandler();

    /**
     * @brief Funkcja wywoływana w przerwaniu na zmianę stanu pinu ECHO.
     *
     * W prostych słowach:
     * Gdy ECHO idzie w górę — włącza stoper; gdy opada — zatrzymuje go i przelicza
     * czas lotu fali dźwiękowej na odległość w milimetrach.
     */
    void echoHandler();

    /**
     * @brief Zwraca ostatnio zmierzoną odległość w mm i kasuje flagę gotowości `dataReady`.
     * @return Odległość w milimetrach lub `0xFFFF` w przypadku timeoutu (braku echa).
     *
     * W prostych słowach:
     * Oddaje wynik ostatniego pomiaru i zaznacza, że wynik został już przeczytany.
     */
    uint16_t getDistanceMm();

    /**
     * @brief Sprawdza, czy dostępny jest nowy wynik pomiaru (lub timeout).
     * @return `true`, jeśli od ostatniego `getDistanceMm()` pojawił się nowy odczyt.
     *
     * W prostych słowach:
     * Mówi programowi autka, czy pojawiła się już świeża odległość do przeszkody.
     */
    bool isReady();    

    /**
     * @brief Statyczny punkt wejścia dla przerwania PIT (przekazuje sterowanie do `instance`).
     * @note Parametr `uint32_t*` jest nieużywany, wymagany przez sygnaturę callbacku `NXP_PIT`.
     */
    static void pitCallback(uint32_t*);

    /**
     * @brief Statyczny punkt wejścia dla przerwania GPIO pinu ECHO.
     *
     * W prostych słowach:
     * Mostek między przerwaniem nóżki procesora a metodą `echoHandler()` tego obiektu.
     */
    static void echoCallback();

private:
    // hardware
    NXP_GPIO triggerPin;        ///< Pin wyjściowy TRIG czujnika HC-SR04.
    NXP_GPIO echoPin;           ///< Pin wejściowy ECHO czujnika HC-SR04.
    NXP_PIT  pitTimer;          ///< Timer PIT odmierzający krok 10 µs (100 kHz).
    uint32_t echoTimeotMs = 40; ///< Maksymalny czas oczekiwania na echo w ms (celowo zachowana literówka w nazwie).
    bool echoWaiting = false;   ///< Flaga oznaczająca, że trwa pomiar czasu trwania impulsu ECHO.
    uint64_t echoStartTick = 0; ///< Znacznik czasu (w tickach 10 µs) początku oczekiwania na echo.

    // timing
    volatile uint64_t ticks10us = 0; ///< Globalny licznik czasu od startu w jednostkach 10 µs.

    volatile uint64_t echoStart = 0; ///< Chwila narastającego zbocza ECHO (w tickach 10 µs).
    volatile uint64_t echoEnd   = 0; ///< Chwila opadającego zbocza ECHO (w tickach 10 µs).

    volatile uint16_t distanceMm = 0; ///< Ostatni wyliczony dystans w mm (lub `0xFFFF` przy timeoucie).
    volatile bool dataReady = false;  ///< Flaga gotowości nowego pomiaru do odczytu.

    // trigger state machine
    volatile uint32_t delayTicks = 0;  ///< Licznik odstępu między kolejnymi impulsami TRIG (1 tick = 10 µs).
    volatile uint32_t pulseTicks = 0;  ///< Licznik czasu trwania aktywnego impulsu TRIG (1 tick = 10 µs).
    volatile bool pulseActive = false; ///< Flaga stanu automatu: `true` gdy pin TRIG jest w stanie wysokim.

    static NXP_SR04* instance; ///< Wskaźnik na jedyną aktywną instancję używaną w przerwaniach ISR.
};


