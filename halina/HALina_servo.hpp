/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina servo controller
 *
 */

/**
 * @file HALina_servo.hpp
 * @brief Abstrakcyjny interfejs serwomechanizmu skrętu przednich kół.
 *
 * W prostych słowach:
 * To „kierownica” naszego autonomicznego bolidu NXP Cup. Serwo ustawia przednie koła
 * pod zadanym kątem na podstawie sygnału sterującego, a ten plik ukrywa szczegóły
 * sprzętowe za prostą funkcją `set(position)`.
 */
#pragma once

namespace halina {

    /**
     * @class Servo
     * @brief Czysto wirtualna klasa bazowa (interfejs) dla sterownika serwa.
     *
     * W prostych słowach:
     * Określa minimalny zestaw operacji potrzebny do sterowania skrętem auta:
     * uruchomienie (`init`) oraz ustawienie pozycji (`set`).
     *
     * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
     *          klas pochodnych przez wskaźnik na `halina::Servo`.
     */
    class Servo {
    public:
        /**
         * @brief Domyślny konstruktor interfejsu serwa.
         *
         * W prostych słowach:
         * Nie robi nic specjalnego — właściwa konfiguracja odbywa się w `init()`.
         */
        Servo() = default;

        /**
         * @brief Inicjalizuje sygnał sterujący serwem (np. kanał PWM o częstotliwości 50 Hz).
         *
         * W prostych słowach:
         * Przygotowuje wyjście serwa i zwykle ustawia bezpieczne parametry startowe.
         */
        virtual void init() = 0;

        /**
         * @brief Ustawia zadaną pozycję kątową serwa.
         * @param position Docelowe wychylenie serwa (dokładny zakres, np. `-1.0..1.0`
         *                 lub stopnie, zależy od konkretnej implementacji sterownika).
         *
         * W prostych słowach:
         * Skręca przednie koła w lewo, prosto albo w prawo zgodnie z decyzją algorytmu
         * śledzenia linii.
         */
        virtual void set(float position) = 0;
    };

}
