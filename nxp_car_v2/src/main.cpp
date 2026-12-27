/**
 * @file main.cpp
 * @brief Punkt wejścia programu: tworzy płytkę i samochód, inicjalizuje je i wchodzi w pętlę główną.
 *
 * W prostych słowach:
 * Tutaj zaczyna się cały firmware. Program tworzy obiekt płytki (sprzęt lub symulator),
 * przekazuje go do obiektu samochodu, a potem bez końca wywołuje jego pętlę pracy.
 */

#include "kitty/app/Car.hpp"
#include "kitty/platform/rt1062/Board.hpp"

/**
 * @brief Główna funkcja programu.
 * @return Teoretycznie 0 (kod nigdy tu nie wraca, bo pętla `for (;;)` działa bez końca).
 *
 * W prostych słowach:
 * Tworzy płytkę i samochód, przygotowuje je (`car.init()`) i od tej pory stale
 * wywołuje `car.proc()` w nieskończonej pętli.
 */
int main() {
    kitty::rt1062::Board board;
    kitty::Car          car{board};

    car.init();
    for (;;) {
        car.proc();
    }
    return 0;
}
