/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina uart controller
 *
 */

/**
 * @file HALina_uart.hpp
 * @brief Abstrakcyjny interfejs portu szeregowego UART.
 *
 * W prostych słowach:
 * UART to „czat” między samochodem a komputerem (po kablu USB albo module Bluetooth).
 * Używamy go do podglądania telemetrii w trakcie testów i do wysyłania komend do
 * terminala (`CommandManager`). Ten plik opisuje wspólny interfejs nadawania i odbioru bajtów.
 *
 * @note Ten plik dołącza `"HALina.hpp"`, który sam dołącza `"HALina_uart.hpp"`
 *       (cykliczna zależność łagodzona przez `#pragma once`).
 */
#pragma once

#include <cstdint>

#include "HALina.hpp"

namespace halina {

    /**
     * @class UART
     * @brief Czysto wirtualna klasa bazowa (interfejs) dla sterowników komunikacji UART.
     *
     * W prostych słowach:
     * Określa podstawowy zestaw operacji potrzebny do rozmowy przez port szeregowy:
     * uruchomienie (`init`), wysłanie całego bufora albo pojedynczego bajtu (`write`)
     * oraz odebranie jednego bajtu (`read`).
     *
     * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
     *          klas pochodnych przez wskaźnik na `halina::UART`.
     */
    class UART {

    public:
        /**
         * @brief Domyślny konstruktor interfejsu UART.
         *
         * W prostych słowach:
         * Tworzy obiekt bazowy; właściwa konfiguracja portu odbywa się w `init()`.
         */
        UART() {
        }

        /**
         * @brief Inicjalizuje peryferium UART (prędkość transmisji, format ramki, piny).
         *
         * W prostych słowach:
         * Otwiera kanał komunikacji z komputerem lub modułem radiowym.
         */
        virtual void init() = 0;

        /**
         * @brief Wysyła ciąg bajtów o zadanej długości przez UART.
         * @param data Wskaźnik na bufor danych do wysłania.
         * @param length Liczba bajtów do wysłania.
         *
         * W prostych słowach:
         * Wysyła całą paczkę danych naraz, np. tekstowy komunikat albo ramkę z pomiarami.
         */
        virtual void write(void const* data, uint16_t length) = 0;

        /**
         * @brief Wysyła pojedynczy bajt (np. znak ASCII) przez UART.
         * @param data Bajt do wysłania.
         *
         * W prostych słowach:
         * Wysyła jedną literę lub liczbę z zakresu 0–255.
         */
        virtual void write(uint8_t data) = 0;

        /**
         * @brief Odczytuje pojedynczy bajt z portu UART.
         * @return Odebrany bajt danych.
         *
         * W prostych słowach:
         * Odbiera jeden znak przysłany np. z klawiatury komputera podczas strojenia auta.
         */
        virtual uint8_t read() = 0;
    };

}
