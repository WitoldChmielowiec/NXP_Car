/**
 * @file Servo.cpp
 * @brief Implementacja sterownika serwa kierownicy RC dla RT1062.
 *
 * W prostych słowach:
 * Przelicza pozycję serwa -1..+1 na czas impulsu PWM (między `minPulseUs` i `maxPulseUs`),
 * a potem na wypełnienie sygnału w okresie `periodUs`. Potrafi też ustawić środek i wyłączyć serwo.
 */
#include "kitty/platform/rt1062/Servo.hpp"

#include <algorithm>

namespace kitty::rt1062 {

/**
 * @brief Zapisuje kanał PWM i konfigurację impulsów.
 * @param pwm Referencja do kanału PWM serwa.
 * @param config Czasy impulsów PWM (min, max, okres).
 */
Servo::Servo(IPwm& pwm, PulseConfig config) : pwm_(pwm), config_(config) {}

/**
 * @brief Inicjalizuje PWM, włącza wyjście i ustawia serwo na środek.
 *
 * W prostych słowach:
 * Przygotowuje sygnał sterujący i od razu ustawia kierownicę prosto.
 */
void Servo::init() {
    pwm_.init();
    pwm_.enable(true);
    center();
}

/**
 * @brief Ustawia położenie serwa.
 * @param normalized Pozycja z zakresu -1.0..+1.0 (przycinana do tego zakresu).
 *
 * W prostych słowach:
 * Liczy środek zakresu impulsów i odchyla go proporcjonalnie do pozycji, a potem przelicza
 * otrzymany czas impulsu na wypełnienie PWM.
 */
void Servo::setPosition(float normalized) {
    position_ = std::clamp(normalized, -1.0f, 1.0f);

    const float centerPulse = (config_.minPulseUs + config_.maxPulseUs) * 0.5f;
    const float halfRange   = (config_.maxPulseUs - config_.minPulseUs) * 0.5f;
    const float pulseUs     = centerPulse + position_ * halfRange;
    pwm_.setDutyCycle(pulseUs / config_.periodUs);
}

/**
 * @brief Ustawia serwo w pozycji środkowej (0.0).
 *
 * W prostych słowach:
 * Ustawia kierownicę prosto.
 */
void Servo::center() {
    setPosition(0.0f);
}

/**
 * @brief Wyłącza serwo.
 *
 * W prostych słowach:
 * Zeruje wypełnienie PWM i wyłącza wyjście, żeby serwo przestało być zasilane.
 */
void Servo::disable() {
    pwm_.setDutyCycle(0.0f);
    pwm_.enable(false);
}

} // namespace kitty::rt1062
