/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina led Line file
 *
 */

/**
 * @file HALina_led_line.hpp
 * @brief Kontener grupujący pasek 8 diod LED sterowanych przez interfejs `halina::GPIO`.
 *
 * W prostych słowach:
 * Auto posiada pasek 8 małych diod LED, który podczas testów świetnie pokazuje np.
 * wykrytą pozycję linii pod kamerą albo aktualny stan automatu jazdy. Ta klasa
 * łączy 8 osobnych pinów w jedną wygodną linijkę diod o numerach 0–7.
 *
 * @note Ten plik dołącza `"HALina.hpp"`, który sam dołącza `"HALina_led_line.hpp"`
 *       (cykliczna zależność łagodzona przez `#pragma once`). Przy samodzielnym
 *       dołączeniu tego nagłówka najpierw wczyta się reszta biblioteki HALina.
 * @note Nagłówek `<gsl/gsl>` nie jest tu bezpośrednio wykorzystywany.
 */
#pragma once

#include <cstdint>

#include "HALina.hpp"
#include <gsl/gsl>

namespace halina {

    /**
     * @class LedLine
     * @brief Klasa zarządzająca linią 8 diod LED reprezentowanych jako obiekty `halina::GPIO`.
     *
     * W prostych słowach:
     * Działa jak świetlna linijka — pozwala zainicjalizować wszystkie 8 diod naraz
     * i zapalać wybraną diodę po jej numerze.
     *
     * @note Przechowywanie referencji `LED0..LED7` obok tablicy wskaźników `LED[8]`
     *       jest nadmiarowe i blokuje domyślny operator przypisania.
     */
    class  LedLine {
        halina::GPIO &LED0; ///< Referencja do diody 0.
        halina::GPIO &LED1; ///< Referencja do diody 1.
        halina::GPIO &LED2; ///< Referencja do diody 2.
        halina::GPIO &LED3; ///< Referencja do diody 3.
        halina::GPIO &LED4; ///< Referencja do diody 4.
        halina::GPIO &LED5; ///< Referencja do diody 5.
        halina::GPIO &LED6; ///< Referencja do diody 6.
        halina::GPIO &LED7; ///< Referencja do diody 7.

        /// Tablica wskaźników ułatwiająca iterację i dostęp po indeksie.
        halina::GPIO *LED[8] = {&LED0, &LED1, &LED2, &LED3, &LED4, &LED5, &LED6, &LED7};

    public:
        /**
         * @brief Tworzy linijkę LED z ośmiu referencji do pinów GPIO.
         * @param LED0 Pin GPIO diody o indeksie 0.
         * @param LED1 Pin GPIO diody o indeksie 1.
         * @param LED2 Pin GPIO diody o indeksie 2.
         * @param LED3 Pin GPIO diody o indeksie 3.
         * @param LED4 Pin GPIO diody o indeksie 4.
         * @param LED5 Pin GPIO diody o indeksie 5.
         * @param LED6 Pin GPIO diody o indeksie 6.
         * @param LED7 Pin GPIO diody o indeksie 7.
         *
         * W prostych słowach:
         * Przekazujesz tutaj osiem pinów procesora podłączonych do kolejnych diod na pasku.
         */
        LedLine(halina::GPIO &LED0, halina::GPIO &LED1, halina::GPIO &LED2, halina::GPIO &LED3, halina::GPIO &LED4,
                        halina::GPIO &LED5, halina::GPIO &LED6, halina::GPIO &LED7) :
                LED0(LED0), LED1(LED1), LED2(LED2), LED3(LED3), LED4(LED4), LED5(LED5), LED6(LED6), LED7(LED7) {}

        /**
         * @brief Inicjalizuje wszystkie 8 diod LED (wywołuje `init()` na każdym pinie).
         *
         * W prostych słowach:
         * Przygotowuje cały pasek diod do świecenia jedną komendą na starcie programu.
         */
        void init() {
            for (int i = 0; i < 8; i++) {
                LED[i]->init();
            }
        }

        /**
         * @brief Zwraca referencję do pinu `GPIO` odpowiadającego diodzie o podanym indeksie.
         * @param i Numer diody z zakresu `0..7`.
         * @return Referencja do wybranego pinu `GPIO` (lub `LED[0]`, gdy `i >= 8`).
         *
         * W prostych słowach:
         * Pozwala wygodnie zapalić lub zgasić konkretną diodę, np. `leds.at(3).set()`.
         *
         * @warning W przypadku podania indeksu `>= 8` funkcja nie zgłasza błędu,
         *          tylko po cichu zwraca pierwszą diodę (`LED[0]`).
         */
        halina::GPIO &at(uint8_t i) {
            if (i >= 8) {
                return *LED[0];
            }
            return *LED[i];
        }
    };
}
