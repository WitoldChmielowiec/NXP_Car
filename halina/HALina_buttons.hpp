/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina buttons controller
 *
 */

/**
 * @file HALina_buttons.hpp
 * @brief Kontener grupujący cztery przyciski sprzętowe oparte o interfejs `halina::GPIO`.
 *
 * W prostych słowach:
 * Na płytce samochodu NXP Cup znajdują się cztery przyciski (np. do uruchamiania
 * przejazdu albo zmiany trybu testowego). Ten plik zbiera je w jedną wygodną grupę,
 * żeby można je było naraz zainicjalizować i odczytywać po numerze od 0 do 3.
 */
#pragma once

#include <cstdint>

#include "HALina_gpio.hpp"

namespace halina{
    /**
     * @class Buttons
     * @brief Klasa zarządzająca zestawem 4 przycisków reprezentowanych jako obiekty `halina::GPIO`.
     *
     * W prostych słowach:
     * Działa jak listwa z czterema przyciskami: przechowuje odwołania do pinów
     * podłączonych do każdego przycisku i pozwala się do nich odwołać po indeksie.
     *
     * @note Przechowywanie referencji `BUTTON0..BUTTON3` obok tablicy wskaźników `BUTTON`
     *       jest nadmiarowe i sprawia, że klasa nie ma domyślnego operatora przypisania.
     */
    class Buttons{
        /// Stała określająca liczbę obsługiwanych przycisków.
        constexpr static auto buttonNumber = 4;
    private:
        halina::GPIO &BUTTON0; ///< Referencja do pinu przycisku 0.
        halina::GPIO &BUTTON1; ///< Referencja do pinu przycisku 1.
        halina::GPIO &BUTTON2; ///< Referencja do pinu przycisku 2.
        halina::GPIO &BUTTON3; ///< Referencja do pinu przycisku 3.

        /// Tablica wskaźników ułatwiająca iterację i dostęp po indeksie.
        halina::GPIO *BUTTON[buttonNumber] = {&BUTTON0, &BUTTON1, &BUTTON2, &BUTTON3};

    public:
        /**
         * @brief Tworzy kontroler przycisków z czterech referencji do pinów GPIO.
         * @param BUTTON0 Pin GPIO pierwszego przycisku (indeks 0).
         * @param BUTTON1 Pin GPIO drugiego przycisku (indeks 1).
         * @param BUTTON2 Pin GPIO trzeciego przycisku (indeks 2).
         * @param BUTTON3 Pin GPIO czwartego przycisku (indeks 3).
         *
         * W prostych słowach:
         * Przekazujesz tutaj cztery konkretne piny mikrokontrolera, do których
         * przylutowane są przyciski na płytce.
         */
        Buttons(GPIO &BUTTON0, GPIO &BUTTON1, GPIO &BUTTON2, GPIO &BUTTON3) :
        BUTTON0(BUTTON0), BUTTON1(BUTTON1), BUTTON2(BUTTON2), BUTTON3(BUTTON3){}

        /**
         * @brief Inicjalizuje wszystkie cztery przyciski (wywołuje `init()` na każdym pinie).
         *
         * W prostych słowach:
         * Uruchamia wszystkie 4 przyciski jedną komendą podczas startu programu.
         */
        void init(){
            for(auto i = 0; i < buttonNumber; i++){
                BUTTON[i]->init();
            }
        }

        /**
         * @brief Zwraca referencję do obiektu `GPIO` odpowiadającego przyciskowi o podanym indeksie.
         * @param i Numer przycisku z zakresu `0..3`.
         * @return Referencja do wybranego pinu `GPIO` (lub `BUTTON[0]`, gdy indeks jest poza zakresem).
         *
         * W prostych słowach:
         * Daje dostęp do wybranego przycisku, np. `buttons.at(2).get()` sprawdza,
         * czy trzeci przycisk jest wciśnięty.
         *
         * @warning W przypadku podania indeksu `>= buttonNumber` funkcja nie zgłasza błędu,
         *          tylko po cichu zwraca przycisk o indeksie `0`.
         */
        GPIO &at(uint8_t i){
            if(i >= buttonNumber){
                return *BUTTON[0];
            }
            return *BUTTON[i];
        }
    };
}
