/**
 * @file IPwm.hpp
 * @brief Interfejs pojedynczego kanału PWM (sygnał o regulowanym wypełnieniu).
 *
 * W prostych słowach:
 * PWM to szybkie włączanie i wyłączanie napięcia — im dłużej jest włączone, tym więcej
 * „mocy” dostaje odbiornik (np. silnik lub serwo). Wypełnienie podaje się jako ułamek
 * od 0.0 (zawsze wyłączone) do 1.0 (zawsze włączone). Na RT1062 to kanał FlexPWM.
 */

#pragma once

namespace kitty {

/**
 * @class IPwm
 * @brief Jeden kanał wyjściowy PWM (kanał FlexPWM na RT1062).
 *
 * W prostych słowach:
 * Pozwala ustawić, jaką część każdego okresu sygnał jest w stanie wysokim (`setDutyCycle`),
 * a także włączyć lub wyłączyć cały kanał (`enable`).
 */
class IPwm {
public:
    virtual ~IPwm() = default;

    /**
     * @brief Inicjalizuje pin i kanał PWM.
     */
    virtual void init() = 0;

    /**
     * @brief Ustawia wypełnienie sygnału PWM.
     * @param duty01 Wypełnienie w zakresie [0.0, 1.0].
     *
     * W prostych słowach:
     * 0.0 = zupełnie wyłączony, 0.5 = połowa mocy, 1.0 = pełne włączenie.
     */
    virtual void setDutyCycle(float duty01) = 0;

    /**
     * @brief Włącza lub wyłącza kanał PWM.
     * @param enabled `true` = kanał aktywny, `false` = wyłączony.
     */
    virtual void enable(bool enabled) = 0;

    /**
     * @brief Zwraca aktualnie ustawione wypełnienie.
     * @return Wypełnienie w zakresie [0.0, 1.0].
     */
    virtual float dutyCycle() const = 0;
};

} // namespace kitty
