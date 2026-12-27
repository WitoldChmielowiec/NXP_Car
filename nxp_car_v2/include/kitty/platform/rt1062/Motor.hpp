/**
 * @file Motor.hpp
 * @brief Nagłówek sterownika silnika szczotkowego przez mostek H dla RT1062.
 *
 * W prostych słowach:
 * Nasz silnik napędowy jest podłączony przez układ „mostka H”, który pozwala kręcić nim
 * w obie strony. Do tego potrzebne są dwa sygnały PWM (jeden dla jazdy do przodu, drugi
 * do tyłu) oraz pin włączający cały mostek. Ta klasa przelicza moc -1..+1 na te sygnały.
 */
#pragma once

#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IPwm.hpp"
#include "kitty/hal/IGpio.hpp"

namespace kitty::rt1062 {

/**
 * @class BrushedMotor
 * @brief Pojedynczy silnik szczotkowy za mostkiem H (dwa wejścia PWM + pin enable).
 *
 * W prostych słowach:
 * Zamienia prostą liczbę mocy (np. 0.5 = pół gazu do przodu, -0.5 = pół gazu do tyłu)
 * na dwa kanały PWM i pin włączający. Zaślepka: samo sterowanie PWM/GPIO też jest
 * na razie udawane.
 * @todo(hw) Potwierdzić tabelę prawdy mostka H na nowej płycie (PWM na IN1/IN2 czy DIR+EN).
 */
class BrushedMotor final : public IMotor {
public:
    /**
     * @brief Konstruktor przypisujący kanały PWM oraz pin włączający mostek H.
     * @param forwardPwm Kanał PWM odpowiadający za obroty do przodu.
     * @param backwardPwm Kanał PWM odpowiadający za obroty do tyłu.
     * @param enablePin Pin wyjściowy włączający/wyłączający mostek H.
     *
     * W prostych słowach:
     * Zapamiętuje, które wyjścia sterują silnikiem, ale niczego jeszcze nie uruchamia.
     */
    BrushedMotor(IPwm& forwardPwm, IPwm& backwardPwm, IGpio& enablePin);

    /** @brief Inicjalizuje PWM i pin enable, ustawia zerową moc i wyłącza silnik. */
    void  init() override;
    /**
     * @brief Ustawia moc silnika.
     * @param power Moc z zakresu -1.0..+1.0 (dodatnia = do przodu, ujemna = do tyłu).
     *
     * W prostych słowach:
     * Przycina moc do dozwolonego zakresu i odpowiednio ustawia PWM przód/tył.
     */
    void  setPower(float power) override;
    /**
     * @brief Hamuje silnik (moc 0 i oba wejścia mostka aktywne).
     *
     * W prostych słowach:
     * Zatrzymuje koła przez zwarcie uzwojeń mostkiem H, zamiast pozwolić im się swobodnie toczyć.
     */
    void  brake() override;
    /**
     * @brief Włącza lub wyłącza mostek H.
     * @param enabled `true` = mostek włączony, `false` = wyłączony (PWM = 0).
     *
     * W prostych słowach:
     * „Odłącza” albo „podłącza” zasilanie do silnika i zeruje PWM przy wyłączaniu.
     */
    void  setEnabled(bool enabled) override;
    /** @brief Zwraca ostatnio ustawioną moc z zakresu -1.0..+1.0. */
    float power() const override { return power_; }
    /** @brief Zwraca `true`, jeśli mostek jest włączony. */
    bool  enabled() const override { return enabled_; }

private:
    /**
     * @brief Przelicza zapisaną moc i stan hamowania na wartości PWM obu kanałów.
     *
     * W prostych słowach:
     * Wewnętrzna funkcja, która faktycznie ustawia PWM przód/tył na podstawie `power_`,
     * `enabled_` i `braking_`.
     */
    void apply();

    IPwm& forwardPwm_;    ///< Kanał PWM jazdy do przodu (IN1).
    IPwm& backwardPwm_;   ///< Kanał PWM jazdy do tyłu (IN2).
    IGpio& enablePin_;    ///< Pin włączający mostek H.
    float  power_      = 0.0f;  ///< Ostatnio ustawiona moc (-1.0..+1.0).
    bool   enabled_    = false; ///< `true`, gdy mostek H jest włączony.
    bool   braking_    = false; ///< `true`, gdy aktywny jest tryb hamowania.
};

} // namespace kitty::rt1062
