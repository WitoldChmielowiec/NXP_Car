/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina pwm controller
 *
 */

/**
 * @file HALina_pwm.hpp
 * @brief Abstrakcyjny interfejs generatora sygnału PWM (Pulse Width Modulation).
 *
 * W prostych słowach:
 * PWM to bardzo szybkie włączanie i wyłączanie napięcia, dzięki któremu można płynnie
 * sterować mocą silników albo kątem skrętu serwa (im dłużej sygnał jest „włączony”
 * w każdym cyklu, tym większe wypełnienie). Ten plik definiuje wspólny interfejs
 * dla sprzętowych kanałów PWM.
 *
 * @note Nagłówek `<gsl/gsl>` nie jest tu bezpośrednio wykorzystywany.
 */
#pragma once

#include <cstdint>

#include <gsl/gsl>

namespace halina {

        /**
         * @class PWM
         * @brief Czysto wirtualna klasa bazowa (interfejs) dla kanałów PWM.
         *
         * W prostych słowach:
         * Ogólny wzorzec kanału PWM w naszym samochodzie, zapewniający inicjalizację
         * i odczyt bieżącego wypełnienia.
         *
         * @note Metoda `setDutyCycle(int32_t value)` jest w tym interfejsie zakomentowana —
         *       zapis wypełnienia realizują bezpośrednio klasy pochodne (prawdopodobnie ze względu
         *       na różne sygnatury lub typy dla silników i serwa).
         * @warning Klasa nie posiada wirtualnego destruktora.
         */
        class PWM {
        public:
            /**
             * @brief Inicjalizuje kanał PWM oraz skojarzony z nim timer sprzętowy.
             *
             * W prostych słowach:
             * Uruchamia „generator impulsów” o odpowiedniej częstotliwości na starcie programu.
             */
            virtual void init() = 0;

//            virtual void setDutyCycle(int32_t value) = 0;

            /**
             * @brief Zwraca bieżące wypełnienie sygnału PWM.
             * @return Aktualna wartość wypełnienia (jednostka i skala zależą od sterownika).
             *
             * W prostych słowach:
             * Pozwala odczytać, jak szeroki impuls PWM jest aktualnie wysyłany z timera.
             */
            virtual int32_t getDutyCycle() = 0;
        };
}
