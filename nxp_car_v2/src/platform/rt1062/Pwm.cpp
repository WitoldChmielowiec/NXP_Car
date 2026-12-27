/**
 * @file Pwm.cpp
 * @brief Implementacja zaślepki sterownika kanału PWM (FlexPWM) dla RT1062.
 *
 * W prostych słowach:
 * Na razie te funkcje tylko pamiętają nazwę kanału, częstotliwość, wypełnienie i stan
 * włączenia — prawdziwy sprzętowy sygnał PWM dopiero powstanie.
 */
#include "kitty/platform/rt1062/Pwm.hpp"

#include <algorithm>

namespace kitty::rt1062 {

/**
 * @brief Zapisuje nazwę kanału i częstotliwość PWM.
 * @param channelName Nazwa kanału/pinu PWM.
 * @param frequencyHz Częstotliwość PWM w hercach.
 */
Pwm::Pwm(const char* channelName, uint16_t frequencyHz)
    : channelName_(channelName), frequencyHz_(frequencyHz) {}

/**
 * @brief Konfiguruje sprzętowy kanał FlexPWM.
 *
 * Zaślepka: nic nie robi.
 * @todo(hw) Skonfigurować podmoduł/zegar FlexPWM, okres z `frequencyHz_` i podłączyć kanał
 *       do pada w IOMUXC.
 */
void Pwm::init() {
    // TODO(hw): skonfigurować podmoduł/zegar FlexPWM, okres z frequencyHz_,
    //           oraz podłączyć kanał do pada w IOMUXC.
}

/**
 * @brief Ustawia wypełnienie PWM (przycinane do 0.0..1.0).
 * @param duty01 Wypełnienie z zakresu 0.0..1.0.
 */
void Pwm::setDutyCycle(float duty01) {
    duty_ = std::clamp(duty01, 0.0f, 1.0f);
    // TODO(hw): wpisać wypełnienie do rejestrów VAL FlexPWM, gdy enabled_.
}

/**
 * @brief Włącza lub wyłącza wyjście PWM.
 * @param enabled `true` = włączone, `false` = wyłączone.
 */
void Pwm::enable(bool enabled) {
    enabled_ = enabled;
    // TODO(hw): ustawić/wyczyścić bity MASK FlexPWM dla tego kanału.
}

} // namespace kitty::rt1062
