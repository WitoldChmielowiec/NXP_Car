/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina adc driver
 *
 */

/**
 * @file HALina_adc.hpp
 * @brief Abstrakcyjny interfejs przetwornika analogowo-cyfrowego (ADC).
 *
 * W prostych słowach:
 * Czujniki w aucie (np. pomiar napięcia baterii albo analogowa kamera liniowa)
 * podają napięcie, a procesor rozumie tylko liczby. Ten plik określa wspólny „pilot”
 * do uruchamiania przetwornika ADC, który zamienia napięcie na liczby, niezależnie
 * od konkretnego modelu układu NXP.
 *
 * @note Nagłówek `<gsl/gsl>` nie jest tu bezpośrednio wykorzystywany.
 */
#pragma once

#include <gsl/gsl>

namespace halina {

    /**
     * @class ADC
     * @brief Czysto wirtualna klasa bazowa (interfejs) dla sterowników ADC.
     *
     * W prostych słowach:
     * To szablon (kontrakt), który mówi, jakie minimalne funkcje musi mieć każdy
     * sterownik przetwornika ADC w naszym samochodzie: potrafić się włączyć (`init`)
     * i rozpocząć pomiar (`startConversion`).
     *
     * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
     *          klas pochodnych przez wskaźnik na `halina::ADC`.
     */
    class ADC {
    public:
        /**
         * @brief Inicjalizuje peryferium ADC oraz jego konfigurację sprzętową.
         *
         * W prostych słowach:
         * Przygotowuje przetwornik do pracy (np. ustawia zegar, rozdzielczość i piny)
         * przed wykonaniem pierwszego pomiaru.
         */
        virtual void init() = 0;

        /**
         * @brief Uruchamia konwersję (pomiar) napięcia na skonfigurowanym kanale ADC.
         *
         * W prostych słowach:
         * Daje sygnał „mierz teraz!”. Odczyt wyniku zależy już od konkretnej
         * implementacji sterownika (np. przez przerwanie albo DMA).
         */
        virtual void startConversion() = 0;
    };
}
