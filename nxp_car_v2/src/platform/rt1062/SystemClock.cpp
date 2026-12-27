/**
 * @file SystemClock.cpp
 * @brief Implementacja programowego zegara systemowego (licznika milisekund) dla RT1062.
 *
 * W prostych słowach:
 * Zegar to po prostu licznik milisekund trzymany w pamięci. Przerwanie SysTick (albo
 * symulacja na komputerze) zwiększa go o 1, a funkcje zwracają czas w milisekundach
 * lub mikrosekundach.
 */
#include "kitty/platform/rt1062/SystemClock.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zwraca liczbę milisekund od startu programu.
 * @return Licznik milisekund.
 */
uint32_t SystemClock::millis() {
    return millis_;
}

/**
 * @brief Zwraca liczbę mikrosekund od startu programu.
 * @return Czas w mikrosekundach (`millis_ * 1000`).
 */
uint32_t SystemClock::micros() {
    return millis_ * 1000u;
}

/**
 * @brief Odczekuje podaną liczbę milisekund.
 * @param ms Czas oczekiwania w milisekundach.
 *
 * W prostych słowach:
 * Na razie zamiast prawdziwego czekania po prostu przesuwa licznik do przodu.
 * @todo(hw) Zamienić na oczekiwanie oparte na SysTick (lub WFI), gdy SysTick będzie podłączony.
 */
void SystemClock::delayMs(uint32_t ms) {
    // TODO(hw): zamienić na oczekiwanie oparte na SysTick (lub WFI), gdy SysTick będzie podłączony.
    advanceMs(ms);
}

/**
 * @brief Obsługa przerwania SysTick: zwiększa licznik milisekund o 1.
 */
void SystemClock::onSysTick() {
    millis_ = millis_ + 1u;
}

/**
 * @brief Ręcznie przesuwa zegar o podaną liczbę milisekund.
 * @param ms Liczba milisekund do dodania.
 */
void SystemClock::advanceMs(uint32_t ms) {
    millis_ += ms;
}

} // namespace kitty::rt1062
