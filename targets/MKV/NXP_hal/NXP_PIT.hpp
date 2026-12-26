/**
 * @file NXP_PIT.hpp
 * @brief Nagłówek sterownika okresowych timerów przerwań PIT (Periodic Interrupt Timer) dla MKV58F24.
 *
 * Moduł PIT posiada 4 niezależne kanały odliczające czas w dół od wartości `LDVAL`
 * z częstotliwością zegara szyny (`kCLOCK_BusClk`). Każdy kanał może wywoływać
 * do 4 zarejestrowanych funkcji zwrotnych (callback).
 *
 * W prostych słowach:
 * To jest precyzyjny „budzik” w mikrokontrolerze. Dzwoni dokładnie co określony ułamek
 * sekundy (np. co 10 µs dla czujnika odległości albo co 20 ms dla enkoderów) i automatycznie
 * uruchamia przypisane zadania w naszym samochodzie NXP Cup.
 */
#pragma once

#include "HALina.hpp"
#include "MKV58F24.h"
#include <functional>
#include <utility>
#include "fsl_clock.h"

/**
 * @class NXP_PIT
 * @brief Obsługa pojedynczego kanału sprzętowego timera PIT z listą do 4 callbacków.
 *
 * W prostych słowach:
 * Jeden obiekt to jeden kanał budzika (od 0 do 3). Możesz ustawić, jak często ma dzwonić
 * i dopisać nawet cztery różne funkcje, które mają się wtedy wykonać.
 */
class NXP_PIT {
private:
    uint8_t channel;                            ///< Numer kanału sprzętowego PIT (0..3).
    uint32_t frequency;                         ///< Docelowa częstotliwość przerwań w Hz.
    void(*callbackFunctions[4])(uint32_t*);     ///< Tablica maksymalnie 4 wskaźników na funkcje zwrotne.
    uint32_t* args[4] = {nullptr};              ///< Tablica argumentów odpowiadających kolejnym callbackom.
    uint8_t callbackNumber = 0;                 ///< Liczba aktualnie zarejestrowanych callbacków (0..4).
public:
    /**
     * @enum CHANNEL
     * @brief Identyfikator jednego z czterech sprzętowych kanałów modułu PIT.
     *
     * W prostych słowach:
     * Pozwala wygodnie wybrać numer budzika (`_0`, `_1`, `_2` lub `_3`).
     */
    enum class CHANNEL : uint8_t {
        _0 = 0,
        _1 = 1,
        _2 = 2,
        _3 = 3
    };

    /**
     * @brief Włącza zegar modułu PIT i aktywuje cały blok (`PIT->MCR = 0`).
     *
     * W prostych słowach:
     * Podłącza zasilanie zegarowe do całego modułu timerów PIT i uruchamia go.
     */
    static void enable();

    /**
     * @brief Wyłącza cały moduł PIT poprzez ustawienie bitu `PIT_MCR_MDIS_MASK`.
     *
     * W prostych słowach:
     * Zatrzymuje wszystkie kanały timera PIT naraz.
     */
    static void disable();

    /**
     * @brief Konstruktor kanału PIT z rejestracją pierwszego callbacku.
     * @param channel Wybrany kanał sprzętowy (`CHANNEL::_0` .. `CHANNEL::_3`).
     * @param frequency Częstotliwość wywoływania przerwania w Hz.
     * @param callbackFunction Pierwsza funkcja zwrotna uruchamiana w przerwaniu.
     * @param arg Wskaźnik na argument przekazywany do funkcji zwrotnej.
     *
     * W prostych słowach:
     * Przygotowuje wybrany kanał budzika, ustawia jego tempo i od razu zapisuje pierwsze
     * zadanie do wykonania (ale jeszcze nie startuje odliczania).
     */
    NXP_PIT(CHANNEL channel, uint32_t frequency, void (*callbackFunction)(uint32_t *), uint32_t *arg) :
        channel(static_cast<uint8_t>(channel)), frequency(frequency) {
        appendCallback(callbackFunction, arg);
    }

    /**
     * @brief Konfiguruje wartość przeładowania `LDVAL`, uruchamia kanał i aktywuje IRQ w NVIC.
     * @return `true` jeśli kanał został uruchomiony; `false` gdy nie zarejestrowano żadnego callbacku.
     *
     * W prostych słowach:
     * Oblicza, do ilu timer ma odliczać, włącza go i podpina przerwanie do procesora.
     */
    bool init();

    /**
     * @brief Zatrzymuje odliczanie kanału i wyłącza jego przerwanie (`TIE` oraz `TEN`).
     *
     * W prostych słowach:
     * Tymczasowo wyłącza konkretny budzik bez ruszania pozostałych kanałów.
     */
    void channelDisable();

    /**
     * @brief Włącza przerwanie i startuje odliczanie kanału (`TIE` oraz `TEN`).
     *
     * W prostych słowach:
     * Wznawia działanie wybranego budzika.
     */
    void channelEnable();

    /**
     * @brief Dopisuje kolejną funkcję zwrotną do wykonania w przerwaniu tego kanału.
     * @param callbackFunction Wskaźnik na funkcję (nie może być `nullptr`).
     * @param arg Argument przekazywany do funkcji.
     *
     * W prostych słowach:
     * Dodaje kolejne zadanie na listę rzeczy do zrobienia, gdy zadzwoni ten kanał timera
     * (maksymalnie 4 zadania na kanał).
     *
     * @note Jeśli limit 4 funkcji jest pełny lub przekazano `nullptr`, wywołanie jest po cichu ignorowane.
     */
    void appendCallback(void(*callbackFunction)(uint32_t*), uint32_t* arg) {
        if (callbackNumber == 4 || callbackFunction == nullptr) {
            return;
        }
        callbackFunctions[callbackNumber] = callbackFunction;
        args[callbackNumber] = arg;
        callbackNumber++;
    }

    /**
     * @brief Wywołuje po kolei wszystkie zarejestrowane callbacki (uruchamiane z ISR).
     *
     * W prostych słowach:
     * Przelatuje po liście zadań i wykonuje każde z nich jedno po drugim.
     */
    void runCallback() {
        for(uint8_t i =0; i < callbackNumber; i++) {
            callbackFunctions[i](args[i]);
        }
    }

    /**
     * @brief Zmienia częstotliwość przerwań kanału przez przeliczenie rejestru `LDVAL`.
     * @param frequency Nowa częstotliwość w Hz.
     *
     * W prostych słowach:
     * Pozwala w locie przyspieszyć lub spowolnić ten budzik.
     */
    void setFrequency(uint32_t frequency);
};





