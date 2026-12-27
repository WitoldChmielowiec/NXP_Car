/**
 * @file IBoard.hpp
 * @brief Interfejs abstrakcyjnej płytki (HAL) udostępniający aplikacji wszystkie peryferia.
 *
 * W prostych słowach:
 * To jest „lista wszystkich części samochodu”, po które może sięgać aplikacja:
 * zegar, wyświetlacz, kamera liniowa, silnik, serwo, czujnik odległości, przyciski i dioda.
 * Aplikacja nie musi wiedzieć, czy działa na prawdziwym mikrokontrolerze, czy w symulatorze —
 * po prostu pyta płytkę o konkretne urządzenie.
 */

#pragma once

#include "kitty/Types.hpp"
#include "kitty/hal/IClock.hpp"
#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/IGpio.hpp"
#include "kitty/hal/ILineCamera.hpp"
#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IServo.hpp"
#include "kitty/hal/IUltrasonic.hpp"
#include "kitty/hal/IUart.hpp"

namespace kitty {

/**
 * @class IBoard
 * @brief Abstrakcyjna płytka: daje aplikacji dostęp do każdego peryferium przez interfejsy HAL.
 *
 * W prostych słowach:
 * Implementują ją `rt1062::Board` (prawdziwy firmware) oraz `sim::SimBoard`
 * (symulator na komputerze i testy). Dzięki temu ta sama aplikacja działa w obu środowiskach.
 */
class IBoard {
public:
    virtual ~IBoard() = default;

    /**
     * @brief Jednorazowa inicjalizacja sprzętu.
     *
     * W prostych słowach:
     * Przygotowuje wszystkie peryferia płytki do pracy — wywoływane raz na starcie programu.
     */
    virtual void init() = 0;

    /**
     * @brief Zwraca dostęp do zegara systemowego.
     * @return Referencja do interfejsu `IClock`.
     */
    virtual IClock&      clock()                     = 0;

    /**
     * @brief Zwraca dostęp do portu szeregowego UART.
     * @return Referencja do interfejsu `IUart`.
     */
    virtual IUart&       uart()                      = 0;

    /**
     * @brief Zwraca dostęp do wyświetlacza tekstowego.
     * @return Referencja do interfejsu `IDisplay`.
     */
    virtual IDisplay&    display()                   = 0;

    /**
     * @brief Zwraca dostęp do wybranej kamery liniowej.
     * @param slot Numer/rola kamery (`CameraSlot`), np. lewa lub prawa.
     * @return Referencja do interfejsu `ILineCamera`.
     */
    virtual ILineCamera& camera(CameraSlot slot)     = 0;

    /**
     * @brief Zwraca dostęp do silnika napędowego.
     * @return Referencja do interfejsu `IMotor`.
     */
    virtual IMotor&      motor()                     = 0;

    /**
     * @brief Zwraca dostęp do serwa kierownicy.
     * @return Referencja do interfejsu `IServo`.
     */
    virtual IServo&      servo()                     = 0;

    /**
     * @brief Zwraca dostęp do czujnika odległości ultradźwiękowego.
     * @return Referencja do interfejsu `IUltrasonic`.
     */
    virtual IUltrasonic& ultrasonic()                = 0;

    /**
     * @brief Zwraca dostęp do wybranego przycisku.
     * @param id Identyfikator przycisku (`ButtonId`).
     * @return Referencja do interfejsu `IGpio` reprezentującego ten przycisk.
     */
    virtual IGpio&       button(ButtonId id)         = 0;

    /**
     * @brief Zwraca dostęp do diody statusowej.
     * @return Referencja do interfejsu `IGpio` reprezentującego diodę LED.
     */
    virtual IGpio&       statusLed()                 = 0;
};

} // namespace kitty
