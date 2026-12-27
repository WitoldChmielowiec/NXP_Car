/**
 * @file Motor.cpp
 * @brief Implementacja sterownika silnika szczotkowego przez mostek H dla RT1062.
 *
 * W prostych słowach:
 * Zamienia prostą liczbę mocy (-1..+1) na dwa sygnały PWM (jazda do przodu i do tyłu)
 * oraz pin włączający mostek H. Pilnuje też zakresu mocy i trybu hamowania.
 */
#include "kitty/platform/rt1062/Motor.hpp"

#include <algorithm>

namespace kitty::rt1062 {

/**
 * @brief Zapisuje referencje do kanałów PWM i pinu enable.
 * @param forwardPwm Kanał PWM jazdy do przodu.
 * @param backwardPwm Kanał PWM jazdy do tyłu.
 * @param enablePin Pin włączający mostek H.
 */
BrushedMotor::BrushedMotor(IPwm& forwardPwm, IPwm& backwardPwm, IGpio& enablePin)
    : forwardPwm_(forwardPwm), backwardPwm_(backwardPwm), enablePin_(enablePin) {}

/**
 * @brief Inicjalizuje silnik w stanie bezpiecznym (zatrzymany, wyłączony).
 *
 * W prostych słowach:
 * Uruchamia PWM i pin enable, zeruje oba kanały i wyłącza mostek, żeby autko nie ruszyło
 * przypadkiem zaraz po starcie.
 */
void BrushedMotor::init() {
    forwardPwm_.init();
    backwardPwm_.init();
    enablePin_.init();
    forwardPwm_.setDutyCycle(0.0f);
    backwardPwm_.setDutyCycle(0.0f);
    enablePin_.write(false);
    enabled_ = false;
}

/**
 * @brief Ustawia moc silnika.
 * @param power Moc z zakresu -1.0..+1.0 (dodatnia = do przodu, ujemna = do tyłu).
 *
 * W prostych słowach:
 * Przycina moc do dozwolonego zakresu, wyłącza tryb hamowania i natychmiast przelicza
 * ją na sygnały PWM.
 */
void BrushedMotor::setPower(float power) {
    power_   = std::clamp(power, -1.0f, 1.0f);
    braking_ = false;
    apply();
}

/**
 * @brief Hamuje silnik.
 *
 * W prostych słowach:
 * Zeruje moc, włącza tryb hamowania (oba wejścia mostka aktywne) i przelicza wyjścia.
 */
void BrushedMotor::brake() {
    power_   = 0.0f;
    braking_ = true;
    apply();
}

/**
 * @brief Włącza lub wyłącza mostek H.
 * @param enabled `true` = mostek włączony, `false` = wyłączony.
 *
 * W prostych słowach:
 * Ustawia pin enable; przy wyłączaniu od razu zeruje oba PWM, a przy włączaniu
 * przywraca dotychczas ustawioną moc.
 */
void BrushedMotor::setEnabled(bool enabled) {
    enabled_ = enabled;
    enablePin_.write(enabled);
    if (!enabled_) {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(0.0f);
    } else {
        apply();
    }
}

/**
 * @brief Przelicza moc, stan włączenia i hamowanie na wartości PWM.
 *
 * W prostych słowach:
 * Wyłączony mostek → oba PWM na 0. Hamowanie → oba PWM na 100%. Moc dodatnia → PWM do przodu,
 * moc ujemna → PWM do tyłu (z wartością dodatnią).
 */
void BrushedMotor::apply() {
    if (!enabled_) {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(0.0f);
        return;
    }
    if (braking_) {
        // TODO(hw): potwierdzić stan hamowania mostka H (oba wejścia wysokie czy wybieg).
        forwardPwm_.setDutyCycle(1.0f);
        backwardPwm_.setDutyCycle(1.0f);
        return;
    }
    if (power_ >= 0.0f) {
        forwardPwm_.setDutyCycle(power_);
        backwardPwm_.setDutyCycle(0.0f);
    } else {
        forwardPwm_.setDutyCycle(0.0f);
        backwardPwm_.setDutyCycle(-power_);
    }
}

} // namespace kitty::rt1062
