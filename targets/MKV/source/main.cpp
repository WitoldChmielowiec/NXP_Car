/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file main.cpp
 * @brief Główny punkt wejścia firmware'u autonomicznego bolidu `KnightRider::Kitty`.
 *
 * W prostych słowach:
 * To jest miejsce, od którego mikrokontroler zaczyna wykonywać nasz program po
 * włączeniu baterii lub naciśnięciu resetu. Najpierw rozpędza zegar procesora do
 * 240 MHz, potem jednorazowo konfiguruje cały samochód (`kitty.init()`), a na końcu
 * w nieskończonej pętli wywołuje `kitty.proc()`, które odpowiada za menu, analizę
 * obrazu z kamery, telemetrię i sterowanie.
 */

#include "logger.h"

#include "HALina.hpp"
#include "NXP_Kitty.hpp"
#include "clock_config.h"
#include "printf.h"

/**
 * @brief Funkcja główna programu (bare-metal — nigdy nie powinna się zakończyć).
 *
 * W prostych słowach:
 * W systemach wbudowanych bez systemu operacyjnego `main()` działa tak długo, jak
 * długo jest zasilanie. Najpierw przygotowuje sprzęt, a potem w kółko wykonuje
 * główną pętlę samochodu.
 */
int main() {
    // Przełącza zegar rdzenia Cortex-M7 w tryb HSRUN (240 MHz z zewnętrznego kwarca 12 MHz).
    BOARD_BootClockRUN();
    // Pobiera referencję do jedynej instancji bolidu (wzorzec singleton).
    Kitty& kitty = Kitty::kitty();
    // Jednorazowa inicjalizacja wszystkich peryferiów, timerów, kamery, silników i menu.
    kitty.init();

    // Główna pętla działania — bez RTOS, krytyczne czasowo rzeczy lecą równolegle w przerwaniach.
    while (true) {
        kitty.proc();
    }
}