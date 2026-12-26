/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina switches controller
 *
 */

/**
 * @file HALina_switches.hpp
 * @brief Kontener grupujący cztery przełączniki sprzętowe (DIP switch) oparte o `halina::GPIO`.
 *
 * W prostych słowach:
 * Na płytce samochodu NXP Cup znajdują się cztery małe przełączniki suwakowe,
 * którymi przed startem można np. wybrać prędkość przejazdu albo włączyć tryb diagnostyczny
 * bez ponownego wgrywania programu. Ten plik zbiera je w jedną wygodną grupę.
 */
#pragma once

#include <cstdint>

#include "HALina_gpio.hpp"

namespace halina{
    /**
     * @class Switches
     * @brief Klasa zarządzająca zestawem 4 przełączników reprezentowanych jako obiekty `halina::GPIO`.
     *
     * W prostych słowach:
     * Działa identycznie jak `Buttons`, tylko dotyczy przełączników, które zostają
     * w ustawionej pozycji (0 lub 1). Pozwala je razem uruchomić i sprawdzać po numerze `0..3`.
     *
     * @note Przechowywanie referencji `SWITCH0..SWITCH3` obok tablicy wskaźników `SWITCHES`
     *       jest nadmiarowe i blokuje domyślny operator przypisania.
     */
    class Switches{
        /// Stała określająca liczbę obsługiwanych przełączników.
        constexpr static auto switchesNumber = 4;
    private:
        halina::GPIO &SWITCH0; ///< Referencja do pinu przełącznika 0.
        halina::GPIO &SWITCH1; ///< Referencja do pinu przełącznika 1.
        halina::GPIO &SWITCH2; ///< Referencja do pinu przełącznika 2.
        halina::GPIO &SWITCH3; ///< Referencja do pinu przełącznika 3.

        /// Tablica wskaźników ułatwiająca iterację i dostęp po indeksie.
        halina::GPIO *SWITCHES[switchesNumber] = {&SWITCH0, &SWITCH1, &SWITCH2, &SWITCH3};

    public:
        /**
         * @brief Tworzy kontroler przełączników z czterech referencji do pinów GPIO.
         * @param SWITCH0 Pin GPIO pierwszego przełącznika (indeks 0).
         * @param SWITCH1 Pin GPIO drugiego przełącznika (indeks 1).
         * @param SWITCH2 Pin GPIO trzeciego przełącznika (indeks 2).
         * @param SWITCH3 Pin GPIO czwartego przełącznika (indeks 3).
         *
         * W prostych słowach:
         * Podajesz tutaj cztery konkretne piny procesora podłączone do przełączników na płytce.
         */
        Switches(GPIO &SWITCH0, GPIO &SWITCH1, GPIO &SWITCH2, GPIO &SWITCH3) :
                SWITCH0(SWITCH0), SWITCH1(SWITCH1), SWITCH2(SWITCH2), SWITCH3(SWITCH3){}

        /**
         * @brief Inicjalizuje wszystkie cztery przełączniki (wywołuje `init()` na każdym pinie).
         *
         * W prostych słowach:
         * Przygotowuje wszystkie 4 przełączniki do odczytu jedną komendą na starcie programu.
         */
        void init(){
            for(auto i = 0; i < switchesNumber; i++){
                SWITCHES[i]->init();
            }
        }

        /**
         * @brief Zwraca referencję do pinu `GPIO` odpowiadającego przełącznikowi o podanym indeksie.
         * @param i Numer przełącznika z zakresu `0..3`.
         * @return Referencja do wybranego pinu `GPIO` (lub `SWITCHES[0]`, gdy `i >= switchesNumber`).
         *
         * W prostych słowach:
         * Pozwala sprawdzić stan konkretnego przełącznika, np. `switches.at(1).get()`.
         *
         * @warning W przypadku podania indeksu `>= switchesNumber` funkcja nie zgłasza błędu,
         *          tylko po cichu zwraca pierwszy przełącznik (`SWITCHES[0]`).
         */
        GPIO &at(uint8_t i){
            if(i >= switchesNumber){
                return *SWITCHES[0];
            }
            return *SWITCHES[i];
        }
    };
}
