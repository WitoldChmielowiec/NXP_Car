/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina motor driver file
 *
 */

/**
 * @file HALina_motor.hpp
 * @brief Abstrakcyjny interfejs pojedynczego silnika napędowego (mostka H).
 *
 * W prostych słowach:
 * To uniwersalny „pedał gazu i hamulec” dla silników napędzających tylne koła bolidu
 * NXP Cup. Kod sterujący prędkością nie musi wiedzieć, jak dokładnie działa mostek H
 * ani jakie rejestry PWM go sterują — używa po prostu metod `setValue`, `block` i `run`.
 */
#pragma once

namespace halina {

    /**
     * @class Motor
     * @brief Czysto wirtualna klasa bazowa (interfejs) dla sterowników silników DC.
     *
     * W prostych słowach:
     * Określa zestaw pięciu poleceń, które musi rozumieć każdy sterownik silnika:
     * uruchomienie, ustawienie mocy, odczyt aktualnej mocy, zablokowanie oraz odblokowanie.
     *
     * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
     *          klas pochodnych przez wskaźnik na `halina::Motor`.
     */
    class Motor {
    public:
        /**
         * @brief Inicjalizuje sterownik silnika (np. kanały PWM i piny kierunku/enable).
         *
         * W prostych słowach:
         * Przygotowuje elektronikę sterującą silnikiem do bezpiecznej pracy na starcie auta.
         */
        virtual void init() = 0;

        /**
         * @brief Ustawia zadaną wartość wysterowania silnika (prędkość / wypełnienie i kierunek).
         * @param value Docelowa wartość sterująca (dokładny zakres i znak zależą od konkretnej
         *              implementacji sterownika, zwykle wartość znormalizowana lub procentowa).
         *
         * W prostych słowach:
         * Reguluje, jak mocno i w którą stronę ma kręcić się koło (np. do przodu lub do tyłu).
         */
        virtual void setValue(float) = 0;

        /**
         * @brief Zwraca aktualnie ustawioną wartość wysterowania silnika.
         * @return Bieżąca wartość zadana silnikowi.
         *
         * W prostych słowach:
         * Pozwala sprawdzić, z jaką mocą aktualnie „ciśniemy gaz” na tym silniku.
         */
        virtual float getValue() = 0;

        /**
         * @brief Blokuje / zatrzymuje pracę silnika (np. wyłącza wyjście enable mostka H).
         *
         * W prostych słowach:
         * Bezpiecznie zatrzymuje albo „blokuje” silnik, np. po wykryciu mety lub błędu.
         */
        virtual void block() = 0;

        /**
         * @brief Odblokowuje / zezwala na pracę silnika po wcześniejszym wywołaniu `block()`.
         *
         * W prostych słowach:
         * Zdejmuje blokadę bezpieczeństwa, żeby silnik znów reagował na `setValue()`.
         */
        virtual void run() = 0;
    };
}