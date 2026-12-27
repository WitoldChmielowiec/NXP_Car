/**
 * @file Board.hpp
 * @brief Nagłówek klasy Board — kompletnej płyty opartej na mikrokontrolerze NXP i.MX RT1062.
 *
 * W prostych słowach:
 * To jest „skrzynka z narzędziami” całego autka. Klasa Board tworzy i posiada wszystkie
 * peryferia (zegar, UART, wyświetlacz OLED, dwie kamery liniowe, silnik, serwo, przyciski,
 * czujnik ultradźwiękowy i diodę LED), a potem udostępnia je programowi przez wspólny
 * interfejs IBoard.
 */
#pragma once

#include "kitty/Types.hpp"
#include "kitty/hal/IBoard.hpp"

#include "kitty/platform/rt1062/Gpio.hpp"
#include "kitty/platform/rt1062/LineScanCamera.hpp"
#include "kitty/platform/rt1062/Lpi2c.hpp"
#include "kitty/platform/rt1062/Motor.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"
#include "kitty/platform/rt1062/Pwm.hpp"
#include "kitty/platform/rt1062/Servo.hpp"
#include "kitty/platform/rt1062/SystemClock.hpp"
#include "kitty/platform/rt1062/Uart.hpp"
#include "kitty/platform/rt1062/Ultrasonic.hpp"

namespace kitty::rt1062 {

/**
 * @class Board
 * @brief Właściciel wszystkich peryferiów nowego autka, udostępniający je przez interfejs IBoard.
 *
 * W prostych słowach:
 * Tworzy wszystkie sterowniki sprzętowe w jednym miejscu i podłącza je do odpowiednich nóżek
 * mikrokontrolera. To jedyne miejsce, które korzysta z pliku Pins.hpp — reszta programu
 * nie musi wiedzieć, pod które fizyczne piny co jest podłączone.
 * @note Docelowo ta klasa jest jedynym miejscem, w którym używana jest tablica pinów z `Pins.hpp`.
 */
class Board final : public IBoard {
public:
    /**
     * @brief Konstruktor składający wszystkie peryferia z pinów z `Pins.hpp`.
     *
     * W prostych słowach:
     * Tworzy obiekty sterowników (UART, I2C, OLED, kamery, PWM silnika, serwo, przyciski,
     * czujnik ultradźwiękowy, LED) i przekazuje im nazwy odpowiednich pinów oraz parametry
     * pracy (np. prędkość UART 921600, częstotliwość PWM).
     */
    Board();

    /**
     * @brief Jednorazowa inicjalizacja wszystkich peryferiów płyty.
     *
     * W prostych słowach:
     * Uruchamia po kolei wszystkie sterowniki, startuje obie kamery i wyłącza diodę LED.
     * Ponowne wywołanie po pierwszej inicjalizacji nic nie robi.
     */
    void init() override;

    /** @brief Zwraca referencję do zegara systemowego (`SystemClock`). */
    IClock&      clock() override { return clock_; }
    /** @brief Zwraca referencję do portu UART telemetrii. */
    IUart&       uart() override { return uart_; }
    /** @brief Zwraca referencję do wyświetlacza OLED podłączonego po I2C. */
    IDisplay&    display() override { return display_; }
    /**
     * @brief Wybiera jedną z dwóch kamer liniowych.
     * @param slot Slot kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @return Referencja do wybranej kamery.
     */
    ILineCamera& camera(CameraSlot slot) override;
    /** @brief Zwraca referencję do silnika szczotkowego. */
    IMotor&      motor() override { return motor_; }
    /** @brief Zwraca referencję do serwa kierownicy. */
    IServo&      servo() override { return servo_; }
    /** @brief Zwraca referencję do czujnika ultradźwiękowego. */
    IUltrasonic& ultrasonic() override { return ultrasonic_; }
    /**
     * @brief Wybiera jeden z czterech przycisków menu.
     * @param id Identyfikator przycisku (`ButtonId::Page`, `Plus`, `Minus` lub `Run`).
     * @return Referencja do wybranego pinu GPIO przycisku.
     */
    IGpio&       button(ButtonId id) override;
    /** @brief Zwraca referencję do pinu diody LED stanu. */
    IGpio&       statusLed() override { return statusLed_; }

private:
    SystemClock    clock_;            ///< Zegar systemowy (licznik milisekund).
    Uart           uart_;             ///< Port UART telemetrii (921600 bodów).
    Lpi2c          i2c_;              ///< Szyna I2C (LPI2C1) pod wyświetlacz OLED.
    OledI2c        display_;          ///< Wyświetlacz OLED SSD1306 podłączony do `i2c_`.

    LineScanCamera cameraA_;          ///< Pierwsza kamera liniowa (slot A).
    LineScanCamera cameraB_;          ///< Druga kamera liniowa (slot B).

    Pwm            motorForwardPwm_;  ///< Kanał PWM odpowiedzialny za jazdę do przodu (IN1).
    Pwm            motorBackwardPwm_; ///< Kanał PWM odpowiedzialny za jazdę do tyłu (IN2).
    Gpio           motorEnable_;      ///< Pin wyjściowy włączający mostek H silnika.
    BrushedMotor   motor_;            ///< Silnik szczotkowy sterowany przez mostek H.

    Pwm            servoPwm_;         ///< Kanał PWM serwa kierownicy (50 Hz).
    Servo          servo_;            ///< Serwo kierownicy.

    Gpio           buttonPage_;       ///< Przycisk zmiany strony menu (aktywny nisko).
    Gpio           buttonPlus_;       ///< Przycisk „plus” (aktywny nisko).
    Gpio           buttonMinus_;      ///< Przycisk „minus” (aktywny nisko).
    Gpio           buttonRun_;        ///< Przycisk „start/run” (aktywny nisko).

    Gpio           ultrasonicTrigger_;///< Pin wyjściowy TRIG czujnika ultradźwiękowego.
    Gpio           ultrasonicEcho_;   ///< Pin wejściowy ECHO czujnika ultradźwiękowego.
    Ultrasonic     ultrasonic_;       ///< Czujnik ultradźwiękowy HC-SR04.

    Gpio           statusLed_;        ///< Pin wyjściowy diody LED statusu.

    bool initialized_ = false;        ///< Flaga zabezpieczająca przed podwójną inicjalizacją.
};

} // namespace kitty::rt1062
