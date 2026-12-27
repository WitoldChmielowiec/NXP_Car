/**
 * @file SystemClock.hpp
 * @brief Nagłówek zegara systemowego (licznik milisekund) dla RT1062.
 *
 * W prostych słowach:
 * Autko potrzebuje „zegarka” do odmierzania czasu — np. żeby poczekać pół sekundy
 * albo sprawdzić, ile milisekund minęło od czegoś. Ten plik opisuje prosty licznik
 * milisekund; na razie jest to zaślepka programowa.
 */
#pragma once

#include "kitty/hal/IClock.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class SystemClock
 * @brief Baza czasu RT1062. Zaślepka (STUB): programowy licznik milisekund.
 *
 * W prostych słowach:
 * Pamięta liczbę milisekund od startu programu i potrafi zwrócić czas w milisekundach,
 * mikrosekundach oraz „odczekać” podaną liczbę milisekund.
 * @todo(hw) Docelowo zasilać `millis_` z `SysTick_Handler` (tyknięcie 1 ms, rdzeń 600 MHz).
 */
class SystemClock final : public IClock {
public:
    /** @brief Zwraca liczbę milisekund od startu programu. */
    uint32_t millis() override;
    /**
     * @brief Zwraca liczbę mikrosekund od startu programu.
     * @return Czas w mikrosekundach (obecnie `millis_ * 1000`, bez drobniejszej rozdzielczości).
     */
    uint32_t micros() override;
    /**
     * @brief Odczekuje podaną liczbę milisekund.
     * @param ms Czas oczekiwania w milisekundach.
     *
     * W prostych słowach:
     * Na razie po prostu przesuwa licznik milisekund do przodu (symulacja oczekiwania).
     */
    void     delayMs(uint32_t ms) override;

    /** @brief Punkt wejścia przerwania SysTick (lub symulacji na komputerze) zwiększający licznik o 1 ms. */
    void onSysTick();
    /**
     * @brief Ręcznie przesuwa zegar o podaną liczbę milisekund (symulacja / testy).
     * @param ms Liczba milisekund do dodania.
     */
    void advanceMs(uint32_t ms);

private:
    volatile uint32_t millis_ = 0; ///< Licznik milisekund od startu programu.
};

} // namespace kitty::rt1062
