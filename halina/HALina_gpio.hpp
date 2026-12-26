/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina gpio class
 *
 */

/**
 * @file HALina_gpio.hpp
 * @brief Abstrakcyjne interfejsy portów (multipleksera) oraz pojedynczych pinów GPIO.
 *
 * W prostych słowach:
 * GPIO to pojedyncze „nóżki” mikrokontrolera, które mogą działać jak włącznik/wyłącznik
 * (np. zapalić diodę LED) albo jak czujnik stanu (np. sprawdzić, czy przycisk jest wciśnięty).
 * Ten plik definiuje uniwersalne funkcje do ich obsługi, niezależne od układu scalonego.
 *
 * @note Nagłówek `<gsl/gsl>` nie jest tu bezpośrednio wykorzystywany.
 */
#pragma once

#include <gsl/gsl>
#include <cstdint>

namespace halina {

    /**
     * @class PORT
     * @brief Abstrakcyjny interfejs konfiguracji multipleksera funkcji pinu (mux).
     *
     * W prostych słowach:
     * Każda nóżka procesora NXP może pełnić jedną z kilku ról (zwykły pin, sygnał PWM,
     * UART itd.). Ta klasa służy do przełączenia pinu w wybraną funkcję.
     *
     * @warning Klasa nie posiada wirtualnego destruktora.
     */
    class PORT {
      public:
        /**
         * @brief Ustawia funkcję multipleksera przypisaną do danego pinu.
         *
         * W prostych słowach:
         * Mówi mikrokontrolerowi, do którego wewnętrznego urządzenia ma podłączyć tę nóżkę.
         */
        virtual void setMux() = 0;
    };

    /**
     * @class GPIO
     * @brief Abstrakcyjny interfejs pojedynczego pinu wejścia/wyjścia ogólnego przeznaczenia.
     *
     * W prostych słowach:
     * To podstawowy klocek w całej bibliotece — korzystają z niego przyciski, przełączniki
     * oraz linijka diod LED. Pozwala ustawiać stan wysoki/niski, przełączać go i odczytywać.
     *
     * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
     *          klas pochodnych przez wskaźnik na `halina::GPIO`.
     */
    class GPIO {
      public:
        /**
         * @enum Mode
         * @brief Tryb pracy pinu GPIO używany przez konkretne implementacje sterowników.
         *
         * W prostych słowach:
         * Określa, czy pin ma słuchać sygnału (`INPUT`), go wysyłać (`OUTPUT`),
         * współpracować z timerem np. pod PWM (`TIMER`), czy zgłaszać przerwanie (`INTERRUPT`).
         */
        enum class Mode : uint8_t {
            INPUT,     ///< Wejście cyfrowe (odczyt stanu, np. przyciski i przełączniki).
            OUTPUT,    ///< Wyjście cyfrowe (sterowanie stanem, np. diody LED).
            TIMER,     ///< Pin podłączony do układu licznikowego (np. PWM).
            INTERRUPT  ///< Wejście wyzwalające przerwanie sprzętowe przy zmianie stanu.
        };

        /**
         * @brief Ustawia stan wysoki (logiczne `1`) na wyjściu pinu.
         *
         * W prostych słowach:
         * „Włącza” pin (podaje na niego napięcie logiczne 1).
         */
        virtual void set() = 0;

        /**
         * @brief Ustawia stan niski (logiczne `0`) na wyjściu pinu.
         *
         * W prostych słowach:
         * „Wyłącza” pin (sprowadza go do napięcia logicznego 0).
         */
        virtual void reset() = 0;

        /**
         * @brief Odczytuje aktualny stan logiczny pinu.
         * @return `true` dla stanu wysokiego, `false` dla stanu niskiego.
         *
         * W prostych słowach:
         * Sprawdza, czy na pinie jest teraz „1” czy „0” (np. czy wciśnięto przycisk).
         */
        virtual bool get() = 0;

        /**
         * @brief Zmienia aktualny stan wyjścia pinu na przeciwny.
         *
         * W prostych słowach:
         * Jeśli było włączone — wyłącza, jeśli wyłączone — włącza (świetne do migania diodą).
         */
        virtual void toggle() = 0;

        /**
         * @brief Inicjalizuje pin GPIO zgodnie z jego konfiguracją (kierunek, podciąganie, mux).
         *
         * W prostych słowach:
         * Przygotowuje konkretną nóżkę procesora do użycia na starcie programu.
         */
        virtual void init() = 0;
    };

} // namespace halina
