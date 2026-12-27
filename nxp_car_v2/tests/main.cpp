/**
 * @file main.cpp
 * @brief Punkt wejścia programu uruchamiającego wszystkie testy jednostkowe.
 *
 * W prostych słowach:
 * To maleńki program, który po prostu prosi framework testowy o uruchomienie
 * wszystkich zarejestrowanych przypadków i zwraca wynik (`0` = sukces, `1` = błędy).
 */

#include "TestFramework.hpp"

/**
 * @brief Uruchamia cały zestaw testów i zwraca jego wynik.
 * @return `0`, jeśli wszystkie testy przeszły; `1` w przeciwnym razie.
 */
int main() {
    return test::runAll();
}
