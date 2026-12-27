/**
 * @file Pwm.hpp
 * @brief Nagłówek sterownika jednego kanału PWM (FlexPWM) dla RT1062.
 *
 * W prostych słowach:
 * Sygnał PWM to szybko przełączany sygnał 0/1, którego średnia wartość zależy od tego,
 * jak długo jest włączony (tzw. wypełnienie). Służy do płynnej regulacji mocy silnika
 * i kąta serwa. Ta klasa na razie tylko pamięta ustawione wypełnienie — prawdziwy
 * sprzętowy FlexPWM dopiero powstanie.
 */
#pragma once

#include "kitty/hal/IPwm.hpp"
#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class Pwm
 * @brief Jeden kanał FlexPWM. Zaślepka (STUB): pamięta tylko wartość wypełnienia.
 *
 * W prostych słowach:
 * Przechowuje nazwę kanału, częstotliwość i wypełnienie (0..1), ale nie steruje jeszcze
 * prawdziwym sprzętem.
 * @todo(hw) Wybrać podmoduł/kanał FlexPWM, ustawić częstotliwość i wypełnienie przez
 *       `PWMx->SM[n].VAL1..VAL5` oraz włączyć multiplekser pinu wyjściowego.
 */
class Pwm final : public IPwm {
public:
    /**
     * @brief Konstruktor opisujący kanał PWM.
     * @param channelName Nazwa kanału/pinu PWM (np. z `Pins.hpp`).
     * @param frequencyHz Częstotliwość sygnału PWM w hercach.
     *
     * W prostych słowach:
     * Zapamiętuje, który kanał to jest i z jaką częstotliwością ma pracować.
     */
    Pwm(const char* channelName, uint16_t frequencyHz);

    /** @brief Konfiguruje sprzętowy kanał PWM (obecnie zaślepka — nic nie robi). */
    void  init() override;
    /**
     * @brief Ustawia wypełnienie sygnału PWM.
     * @param duty01 Wypełnienie z zakresu 0.0..1.0 (przycinane do tego zakresu).
     *
     * W prostych słowach:
     * 0.0 = zawsze wyłączony, 1.0 = zawsze włączony, 0.5 = pół mocy.
     */
    void  setDutyCycle(float duty01) override;
    /**
     * @brief Włącza lub wyłącza wyjście PWM.
     * @param enabled `true` = PWM włączony, `false` = wyłączony.
     */
    void  enable(bool enabled) override;
    /** @brief Zwraca ostatnio ustawione wypełnienie (0.0..1.0). */
    float dutyCycle() const override { return duty_; }
    /** @brief Zwraca częstotliwość PWM w hercach. */
    uint16_t frequencyHz() const { return frequencyHz_; }

private:
    const char* channelName_;     ///< Nazwa kanału/pinu PWM.
    uint16_t    frequencyHz_;     ///< Częstotliwość PWM w hercach.
    float       duty_ = 0.0f;     ///< Ostatnio ustawione wypełnienie (0.0..1.0).
    bool        enabled_ = false; ///< `true`, gdy wyjście PWM jest włączone.
};

} // namespace kitty::rt1062
