/**
 * @file Board.cpp
 * @brief Implementacja klasy Board — tworzenia, podłączania i inicjalizacji wszystkich peryferiów RT1062.
 *
 * W prostych słowach:
 * Tutaj powstają wszystkie sterowniki autka z przypisanymi pinami z `Pins.hpp`,
 * a `Board::init()` po kolei je uruchamia i wybiera między kamerą A/B oraz przyciskami.
 */
#include "kitty/platform/rt1062/Board.hpp"
#include "kitty/platform/rt1062/Pins.hpp"

namespace kitty::rt1062 {

/**
 * @brief Tworzy wszystkie peryferia i przypisuje im piny oraz parametry pracy.
 *
 * W prostych słowach:
 * Składa autko z klocków: łączy UART z pinami telemetrii, OLED z I2C, kamery z ich pinami
 * CLK/SI i kanałami ADC, silnik z dwoma PWM-ami 20 kHz i pinem enable, serwo z PWM 50 Hz,
 * przyciski jako wejścia z pull-upem, czujnik ultradźwiękowy oraz diodę LED.
 */
Board::Board()
    : clock_(),
      uart_(pins::kUartTelemetry, 921600),
      i2c_(pins::kOledScl, pins::kOledSda, 400000),
      display_(i2c_),
      cameraA_(pins::kCamA_Clk, pins::kCamA_Si, 0),
      cameraB_(pins::kCamB_Clk, pins::kCamB_Si, 1),
      motorForwardPwm_(pins::kMotorForwardPwm, 20000),
      motorBackwardPwm_(pins::kMotorBackwardPwm, 20000),
      motorEnable_(pins::kMotorEnablePin, true, false),
      motor_(motorForwardPwm_, motorBackwardPwm_, motorEnable_),
      servoPwm_(pins::kServoPwm, 50),
      servo_(servoPwm_),
      buttonPage_(pins::kButtonPage, false, true),
      buttonPlus_(pins::kButtonPlus, false, true),
      buttonMinus_(pins::kButtonMinus, false, true),
      buttonRun_(pins::kButtonRun, false, true),
      ultrasonicTrigger_(pins::kUltrasonicTrigger, true, false),
      ultrasonicEcho_(pins::kUltrasonicEcho, false, false),
      ultrasonic_(pins::kUltrasonicTrigger, pins::kUltrasonicEcho),
      statusLed_(pins::kStatusLed, true, false) {}

/**
 * @brief Jednorazowo inicjalizuje wszystkie peryferia płyty.
 *
 * W prostych słowach:
 * Jeśli płyta nie była jeszcze inicjalizowana, uruchamia po kolei UART, wyświetlacz,
 * obie kamery (i od razu je startuje), silnik, serwo, cztery przyciski, czujnik
 * ultradźwiękowy oraz diodę LED (którą od razu gasi).
 * @note Kolejne wywołanie `init()` jest ignorowane dzięki fladze `initialized_`.
 */
void Board::init() {
    if (initialized_) return;

    // Zegar/SysTick: TODO(hw) włączyć SysTick 1 ms w kodzie startowym (docs/DRIVERS.md).
    uart_.init();
    display_.init();

    cameraA_.init();
    cameraB_.init();
    cameraA_.start();
    cameraB_.start();

    motor_.init();
    servo_.init();

    buttonPage_.init();
    buttonPlus_.init();
    buttonMinus_.init();
    buttonRun_.init();

    ultrasonic_.init();
    statusLed_.init();
    statusLed_.write(false);

    initialized_ = true;
}

/**
 * @brief Wybiera kamerę liniową na podstawie slotu.
 * @param slot Slot kamery (`CameraSlot::A` dla kamery A, w przeciwnym razie kamera B).
 * @return Referencja do odpowiedniej kamery.
 */
ILineCamera& Board::camera(CameraSlot slot) {
    return slot == CameraSlot::A ? cameraA_ : cameraB_;
}

/**
 * @brief Wybiera pin przycisku na podstawie identyfikatora.
 * @param id Identyfikator przycisku (`Page`, `Plus`, `Minus`, `Run`).
 * @return Referencja do pinu GPIO wybranego przycisku (nieznany identyfikator → `Run`).
 */
IGpio& Board::button(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

} // namespace kitty::rt1062
