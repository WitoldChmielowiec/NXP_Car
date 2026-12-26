/**
 * @file commandManager.cpp
 * @brief Implementacja callbacków dla wyłączonego obecnie terminala komend tekstowych.
 *
 * W prostych słowach:
 * Dawniej samochód pozwalał wpisywać z komputera polecenia tekstowe typu `m 0.3`
 * (gaz) albo `s -0.2` (skręt). Ten plik zamieniał tekst na liczby i sterował autkiem.
 * Dziś nie jest już kompilowany — w `Kitty::uartCallback()` używamy prostszych,
 * jednoznakowych komend przez `UART0`.
 */

#include <command_terminal/Command.h>
#include "commandManager.h"
#include "NXP_Kitty.hpp"

/**
 * @brief Parsuje liczbę `float` z argumentu komendy i ustawia moc obu silników.
 * @param data Napis zawierający argument po nazwie komendy.
 *
 * W prostych słowach:
 * Wyciąga jedną liczbę z tekstu i podaje ją jednocześnie na lewe oraz prawe koło.
 */
void motorsCallback(const char* data) {
    auto [m] = parser::get<float>(data);
    Kitty::kitty().motors.setValue(m, m);
}

/**
 * @brief Parsuje liczbę `float` z argumentu komendy i ustawia pozycję serwa skrętu.
 * @param data Napis zawierający argument po nazwie komendy.
 *
 * W prostych słowach:
 * Wyciąga jedną liczbę z tekstu i skręca przednie koła na zadaną pozycję.
 */
void servoCallback(const char* data) {
    auto [s] = parser::get<float>(data);
    Kitty::kitty().servo.set(s);
}

/**
 * @brief Natychmiast zeruje moc silników i wyłącza sterowanie serwem.
 *
 * W prostych słowach:
 * Awaryjny przycisk „STOP” w starym terminalu tekstowym.
 */
void stopCallback(const char*) {
    Kitty::kitty().motors.setValue(0.0f, 0.0f);
    Kitty::kitty().servo.disable();
}