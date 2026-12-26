/**
 * @file algorithm_test.cpp
 * @brief Testy jednostkowe GoogleTest dla klasy `Algorithm` uruchamiane na komputerze (x86).
 *
 * W prostych słowach:
 * Zamiast wgrywać kod na samochód za każdym razem, kiedy poprawiamy algorytm kamery,
 * ten plik pozwala uruchomić „suchy test” na zwykłym laptopie na wcześniej nagranych
 * klatkach z toru (`line_test_data.hpp`) i sprawdzić, czy algorytm dobrze znajduje środek.
 *
 * @warning UWAGA — NIEAKTUALNE API: testy pochodzą ze starszej wersji `Algorithm` i obecnie
 *          nie kompilują się bez aktualizacji. Konstruktor `Algorithm` wymaga teraz referencji
 *          do `encoderLeft`, `encoderRight`, `differential` oraz `params`, a metoda
 *          `calculatePosition()` przyjmuje dodatkowo parametr `currentMillis`.
 */

#include <gtest/gtest.h>
#include <algorithms/camera.hpp>
#include "line_test_data.hpp"

/**
 * @brief Sprawdza zachowanie algorytmu dla całkowicie czarnego/pustego bufora (same zera).
 *
 * W prostych słowach:
 * Karmi algorytm tysiącem identycznych „ciemnych” klatek i oczekuje, że wyliczona pozycja
 * ustabilizuje się dokładnie na środku (`0`).
 */
TEST(Algorithm, findThreshold) {
    uint16_t cameraBuffer[128] = {0};
    Algorithm algorithm;

    for (size_t i = 0; i < 1000; i++) {
        algorithm.calculatePosition(cameraBuffer);
    }

    ASSERT_EQ(0, algorithm.calculatePosition(cameraBuffer));    
}

/**
 * @brief Sprawdza reakcję algorytmu na nagraną klatkę z linią przesuniętą w stronę lewą (`left_side`).
 *
 * W prostych słowach:
 * Oczekuje wyniku w okolicach `-28` (z tolerancją `±5`), czyli sygnału „skręć w jedną stronę”.
 */
TEST(Algorithm, LeftSide) {
    Algorithm algorithm;

    for (size_t i = 0; i < 1000; i++) {
        algorithm.calculatePosition(left_side);
    }

    EXPECT_NEAR(-28, algorithm.calculatePosition(left_side), 5);
}

/**
 * @brief Sprawdza reakcję algorytmu na nagraną klatkę z linią przesuniętą w stronę prawą (`right_side`).
 *
 * W prostych słowach:
 * Oczekuje wyniku w okolicach `+32` (z tolerancją `±5`), czyli sygnału „skręć w drugą stronę”.
 */
TEST(Algorithm, RightSide) {
    Algorithm algorithm;

    for (size_t i = 0; i < 1000; i++) {
        algorithm.calculatePosition(right_side);
    }

    EXPECT_NEAR(32, algorithm.calculatePosition(right_side), 5);
}