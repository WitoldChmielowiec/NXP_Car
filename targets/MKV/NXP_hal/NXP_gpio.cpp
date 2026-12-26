/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_gpio.cpp
 * @brief Obsługa przerwań zewnętrznych portów A–E oraz inicjalizacja pinów `NXP_GPIO`.
 *
 * W prostych słowach:
 * Gdy na którymś z pinów z włączonym przerwaniem (np. `ECHO` z czujnika ultradźwiękowego
 * na `PTD8`) zmieni się napięcie, procesor natychmiast przerywa bieżące zadanie i skacze
 * do odpowiedniego handlera (`PORTA_IRQHandler`..`PORTE_IRQHandler`). Ten plik sprawdza,
 * który dokładnie pin „zgłosił się”, kasuje jego flagę i uruchamia przypisaną funkcję.
 */

#include "NXP_gpio.hpp"

/// Tablice zarejestrowanych przerwań dla każdego portu (max 32 piny na port).
NXP_GPIO::Interrupt NXP_GPIO::portAInterrupts[32];
NXP_GPIO::Interrupt NXP_GPIO::portBInterrupts[32];
NXP_GPIO::Interrupt NXP_GPIO::portCInterrupts[32];
NXP_GPIO::Interrupt NXP_GPIO::portDInterrupts[32];
NXP_GPIO::Interrupt NXP_GPIO::portEInterrupts[32];

/**
 * @brief Szuka pierwszego pinu, którego flaga przerwania jest ustawiona w `ISFR`, kasuje ją i wywołuje callback.
 * @param port_base Rejestry portu (`PORTA`..`PORTE`).
 * @param portInterrupts Tablica zarejestrowanych handlerów tego portu.
 *
 * @note Funkcja wychodzi po obsłużeniu pierwszego pasującego pinu (`return;`).
 *       Jeśli jednocześnie zgłoszą się dwa piny, drugi wywoła przerwanie natychmiast po powrocie.
 *       Ponadto zmienna `i` jest `static`, co nie jest bezpieczne przy zagnieżdżonych przerwaniach
 *       różnych portów o różnych priorytetach.
 *
 * W prostych słowach:
 * Sprawdza „rejestr zgłoszeń” portu, znajduje pin, który wywołał alarm, odhacza go
 * (wpisanie 1 do `ISFR` kasuje flagę w Kinetis) i uruchamia przypisaną funkcję obsługi.
 */
void callFunction(PORT_Type* port_base, NXP_GPIO::Interrupt* portInterrupts) {
    uint32_t ifsr = port_base->ISFR;
    static uint32_t i;
    for(i = 0; i < 32; i++) {
        if (portInterrupts[i].mask & ifsr) {
            // W układach NXP Kinetis zapis '1' do bitu ISFR (write-1-to-clear) kasuje flagę przerwania.
            port_base->ISFR = portInterrupts[i].mask;
            portInterrupts[i].callbackHandler();
            return;
        }
    }
}

extern "C" {
/** @brief Sprzętowy handler przerwań dla wszystkich pinów `PORTA`. */
void PORTA_IRQHandler(void) {
    callFunction(PORTA, NXP_GPIO::portAInterrupts);
}

/** @brief Sprzętowy handler przerwań dla wszystkich pinów `PORTB`. */
void PORTB_IRQHandler(void) {
    callFunction(PORTB, NXP_GPIO::portBInterrupts);
}

/** @brief Sprzętowy handler przerwań dla wszystkich pinów `PORTC`. */
void PORTC_IRQHandler(void) {
    callFunction(PORTC, NXP_GPIO::portCInterrupts);
}

/** @brief Sprzętowy handler przerwań dla wszystkich pinów `PORTD` (m.in. Echo czujnika HC-SR04 na `PTD8`). */
void PORTD_IRQHandler(void) {
    callFunction(PORTD, NXP_GPIO::portDInterrupts);
}

/** @brief Sprzętowy handler przerwań dla wszystkich pinów `PORTE`. */
void PORTE_IRQHandler(void) {
    callFunction(PORTE, NXP_GPIO::portEInterrupts);
}
}

/**
 * @brief Inicjalizuje zegar portu, kierunek pinu (wejście/wyjście) oraz opcjonalne przerwanie NVIC.
 *
 * W prostych słowach:
 * Włącza zasilanie zegarowe dla odpowiedniego portu, ustawia czy nóżka ma wysyłać sygnał
 * (`OUTPUT`), tylko go czytać (`INPUT`), czy dodatkowo natychmiast budzić procesor przy
 * zmianie napięcia (`INTERRUPT`).
 */
void NXP_GPIO::init() {
    if (port_base == PORTA) {
        CLOCK_EnableClock(kCLOCK_PortA);
    } else if (port_base == PORTB) {
        CLOCK_EnableClock(kCLOCK_PortB);
    } else if (port_base == PORTC) {
        CLOCK_EnableClock(kCLOCK_PortC);
    } else if (port_base == PORTD) {
        CLOCK_EnableClock(kCLOCK_PortD);
    } else if (port_base == PORTE) {
        CLOCK_EnableClock(kCLOCK_PortE);
    }

    gpio_pin_config_t config;
    if (mode == halina::GPIO::Mode::OUTPUT) {
        config = {
                kGPIO_DigitalOutput,
                0
        };
        GPIO_PinInit(base, pin, &config);
        PORT_SetPinMux(port_base, pin, kPORT_MuxAsGpio);
    } else if (mode == halina::GPIO::Mode::INPUT) {
        config = {
                kGPIO_DigitalInput,
                0
        };
        GPIO_PinInit(base, pin, &config);
        PORT_SetPinMux(port_base, pin, kPORT_MuxAsGpio);
    } else if (mode == halina::GPIO::Mode::INTERRUPT) {
        config = {
                kGPIO_DigitalInput,
                0
        };
        GPIO_PinInit(base, pin, &config);
        PORT_SetPinMux(port_base, pin, kPORT_MuxAsGpio);

        if (callbackHandler) {
            PORT_SetPinInterruptConfig(port_base, pin, configInterrupt);
        }

        // Rejestracja callbacku w tablicy portu i odblokowanie przerwania w kontrolerze NVIC.
        if (port_base == PORTA) {
            NXP_GPIO::appendInterrupt(portAInterrupts, this);
            NVIC_ClearPendingIRQ(PORTA_IRQn);
            NVIC_EnableIRQ(PORTA_IRQn);
        } else if (port_base == PORTB) {
            NXP_GPIO::appendInterrupt(portBInterrupts, this);
            NVIC_ClearPendingIRQ(PORTB_IRQn);
            NVIC_EnableIRQ(PORTB_IRQn);
        } else if (port_base == PORTC) {
            NXP_GPIO::appendInterrupt(portCInterrupts, this);
            NVIC_ClearPendingIRQ(PORTC_IRQn);
            NVIC_EnableIRQ(PORTC_IRQn);
        } else if (port_base == PORTD) {
            NXP_GPIO::appendInterrupt(portDInterrupts, this);
            NVIC_ClearPendingIRQ(PORTD_IRQn);
            NVIC_EnableIRQ(PORTD_IRQn);
        } else if (port_base == PORTE) {
            NXP_GPIO::appendInterrupt(portEInterrupts, this);
            NVIC_ClearPendingIRQ(PORTE_IRQn);
            NVIC_EnableIRQ(PORTE_IRQn);
        }
    }
}