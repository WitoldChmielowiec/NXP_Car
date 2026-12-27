/**
 * @file IUltrasonic.hpp
 * @brief Interfejs nieblokującego czujnika odległości ultradźwiękowego (klasy HC-SR04).
 *
 * W prostych słowach:
 * Czujnik wysyła krótki impuls ultradźwiękowy i mierzy czas, po jakim wróci echo.
 * Na tej podstawie oblicza odległość do przeszkody w milimetrach. Pomiar działa „w tle”,
 * więc program nie musi czekać — tylko pyta, czy nowy wynik jest już gotowy.
 */

#pragma once

#include <cstdint>

namespace kitty {

/**
 * @class IUltrasonic
 * @brief Nieblokujący czujnik odległości ultradźwiękowy (klasa HC-SR04).
 *
 * W prostych słowach:
 * Po wywołaniu `init()` czujnik wykonuje pomiary. Aplikacja sprawdza `isReady()`,
 * a następnie odbiera wynik przez `getDistanceMm()`. Gdy echo nie wróci na czas,
 * zwracana jest specjalna wartość `kNoEcho`.
 */
class IUltrasonic {
public:
    static constexpr uint16_t kNoEcho = 0xFFFF; ///< Wartość zwracana, gdy echo nie wróciło (przekroczenie czasu).

    virtual ~IUltrasonic() = default;

    /**
     * @brief Inicjalizuje piny czujnika (Trigger/Echo) i jego obsługę.
     */
    virtual void init() = 0;

    /**
     * @brief Sprawdza, czy dostępny jest nowy pomiar (lub czy nastąpił timeout).
     * @return `true`, gdy nowy wynik jest gotowy do odebrania.
     */
    virtual bool isReady() const = 0;

    /**
     * @brief Zwraca ostatni pomiar odległości w milimetrach.
     * @return Odległość w milimetrach lub `kNoEcho`, gdy echo przekroczyło czas oczekiwania.
     *
     * Wywołanie konsumuje flagę gotowości. W prostych słowach:
     * „Podaj zmierzoną odległość i przygotuj czujnik na kolejny pomiar”.
     */
    virtual uint16_t getDistanceMm() = 0;
};

} // namespace kitty
