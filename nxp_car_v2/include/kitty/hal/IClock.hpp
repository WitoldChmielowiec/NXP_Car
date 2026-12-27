/**
 * @file IClock.hpp
 * @brief Interfejs monotonicznej bazy czasu (milisekundy, mikrosekundy, opóźnienia).
 *
 * W prostych słowach:
 * To jest „zegarek” samochodu, z którego korzystają wszystkie inne moduły, żeby mierzyć
 * upływ czasu (np. co ile odświeżyć ekran albo jak długo trwa bieg). Na RT1062 opiera się
 * na SysTick, a na komputerze — na programowym liczniku.
 */

#pragma once

#include <cstdint>

namespace kitty {

/**
 * @class IClock
 * @brief Monotoniczna baza czasu. Na RT1062 oparta na SysTick; na hoście na liczniku programowym.
 *
 * W prostych słowach:
 * Zegar działa tylko w jedną stronę — czas nigdy nie cofa się do tyłu.
 * Dzięki temu można bezpiecznie liczyć różnice czasu między dwoma pomiarami.
 */
class IClock {
public:
    virtual ~IClock() = default;

    /**
     * @brief Zwraca liczbę milisekund od startu zegara.
     * @return Czas w milisekundach.
     */
    virtual uint32_t millis() = 0;

    /**
     * @brief Zwraca liczbę mikrosekund od startu zegara.
     * @return Czas w mikrosekundach.
     */
    virtual uint32_t micros() = 0;

    /**
     * @brief Zatrzymuje program na zadany czas.
     * @param ms Liczba milisekund do odczekania.
     *
     * W prostych słowach:
     * „Poczekaj chwilę” — funkcja blokuje działanie programu na podany czas.
     */
    virtual void     delayMs(uint32_t ms) = 0;
};

} // namespace kitty
