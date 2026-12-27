/**
 * @file IServo.hpp
 * @brief Interfejs serwa kierownicy z pozycją znormalizowaną do zakresu [-1.0, +1.0].
 *
 * W prostych słowach:
 * Serwo to mały silnik, który ustawia się w konkretnej pozycji kątowej — tutaj służy do
 * skręcania kołami. Pozycję podaje się jako liczbę od -1.0 (maksymalnie w jedną stronę)
 * przez 0.0 (środek) do +1.0 (maksymalnie w drugą stronę).
 */

#pragma once

namespace kitty {

/**
 * @class IServo
 * @brief Serwo kierownicy. Pozycja znormalizowana do [-1.0, +1.0] (0 = środek).
 *
 * W prostych słowach:
 * Wartość 0 ustawia koła prosto, a -1.0 i +1.0 to skrajne wychylenia.
 * To, który znak oznacza skręt w lewo, zależy od mechaniki zamontowanego serwa.
 */
class IServo {
public:
    virtual ~IServo() = default;

    /**
     * @brief Inicjalizuje pin PWM oraz kalibrację serwa.
     */
    virtual void init() = 0;

    /**
     * @brief Ustawia znakowaną pozycję znormalizowaną.
     * @param normalized Pozycja w zakresie [-1.0, +1.0]; konwencja znaku zależy od mechaniki.
     */
    virtual void setPosition(float normalized) = 0;

    /**
     * @brief Ustawia serwo w położeniu środkowym (0.0).
     */
    virtual void center() = 0;

    /**
     * @brief Wyłącza sygnał sterujący serwa (serwo przestaje być utrzymywane w pozycji).
     */
    virtual void disable() = 0;

    /**
     * @brief Zwraca ostatnio ustawioną pozycję serwa.
     * @return Pozycja znormalizowana w zakresie [-1.0, +1.0].
     */
    virtual float position() const = 0;
};

} // namespace kitty
