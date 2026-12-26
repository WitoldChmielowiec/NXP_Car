/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_gpio.hpp
 * @brief Implementacja interfejsów GPIO oraz konfiguracji multipleksera pinów (PORT) dla MKV58F24.
 *
 * W prostych słowach:
 * Każda „nóżka” (pin) mikrokontrolera może robić różne rzeczy: być zwykłym włącznikiem
 * (np. dla diody LED albo sygnału Trigger), odczytywać przycisk, reagować natychmiast na
 * zmianę napięcia (przerwanie — np. Echo z czujnika odległości) albo zostać przełączona
 * do peryferium takiego jak UART czy PWM (`NXP_PORT`). Ten plik udostępnia proste funkcje
 * do sterowania tymi nóżkami.
 */

#pragma once

#include "fsl_port.h"
#include "fsl_gpio.h"
#include "HALina_gpio.hpp"

/**
 * @class NXP_GPIO
 * @brief Reprezentuje pojedynczy pin GPIO (wyjście, wejście lub wejście z przerwaniem zboczowym).
 *
 * W prostych słowach:
 * Obiekt tej klasy pozwala łatwo zrobić `set()` (włącz), `reset()` (wyłącz), `toggle()`
 * (przełącz) albo `get()` (sprawdź stan 0/1) bez pamiętania nazw rejestrów sprzętowych.
 */
class NXP_GPIO : public halina::GPIO {
private:
    PORT_Type* port_base;             ///< Wskaźnik na rejestr konfiguracyjny portu (`PORTA`..`PORTE`).
    GPIO_Type* base;                  ///< Wskaźnik na rejestr danych portu (`GPIOA`..`GPIOE`).
    uint32_t pin;                     ///< Numer pinu w porcie (0..31).
    halina::GPIO::Mode mode;          ///< Tryb pracy: `OUTPUT`, `INPUT` lub `INTERRUPT`.
    port_interrupt_t configInterrupt; ///< Typ wyzwalania przerwania (np. zbocze narastające/opadające/oba).

public:
    /**
     * @class Interrupt
     * @brief Wpis tablicy przerwań łączący maskę bitową pinu ze funkcją zwrotną (callback).
     */
    class Interrupt {
    public:
        uint32_t mask = 0;                 ///< Maska bitowa `1u << pin` do porównania z rejestrem `ISFR`.
        void (*callbackHandler)() = nullptr; ///< Funkcja wywoływana po wystąpieniu przerwania na tym pinie.
    };

    /// Statyczne tablice zarejestrowanych przerwań dla każdego portu (`PORTA`..`PORTE`).
    static Interrupt portAInterrupts[32];
    static Interrupt portBInterrupts[32];
    static Interrupt portCInterrupts[32];
    static Interrupt portDInterrupts[32];
    static Interrupt portEInterrupts[32];

    void (*callbackHandler)(); ///< Callback przypisany do tego konkretnego pinu (dla trybu `INTERRUPT`).

public:
    /**
     * @brief Konstruktor obiektu `NXP_GPIO`.
     *
     * W prostych słowach:
     * Zapamiętuje, o którą nóżkę chodzi, czy ma być wyjściem, wejściem czy przerwaniem,
     * oraz jaką funkcję wywołać, gdy napięcie na niej się zmieni.
     */
    NXP_GPIO(PORT_Type* port_base, GPIO_Type *base, uint32_t pin, halina::GPIO::Mode mode = halina::GPIO::Mode::OUTPUT, port_interrupt_t configInterrupt = kPORT_InterruptOrDMADisabled, void (*callbackHandler)() = nullptr):
            port_base(port_base),
            base(base),
            pin(pin),
            mode(mode),
            configInterrupt(configInterrupt),
            callbackHandler(callbackHandler) {
    }

    /**
     * @brief Włącza zegar portu, ustawia kierunek pinu oraz ewentualne przerwanie w NVIC.
     *
     * W prostych słowach:
     * Przygotowuje fizyczną nóżkę mikrokontrolera do pracy zgodnie z trybem wybranym w konstruktorze.
     */
    void init() override;

    /** @brief Ustawia stan wysoki (1) na pinie. W prostych słowach: „włącza” pin. */
    inline void set() override {
        GPIO_PortSet(base, 1U << pin);
    }

    /** @brief Ustawia stan niski (0) na pinie. W prostych słowach: „wyłącza” pin. */
    inline void reset() override {
        GPIO_PortClear(base, 1U << pin);
    }

    /** @brief Odczytuje aktualny stan logiczny pinu (`true` = 1, `false` = 0). */
    bool get() override {
        return static_cast<bool>(GPIO_PinRead(base, pin));
    }

    /** @brief Zmienia stan pinu wyjściowego na przeciwny (0→1 lub 1→0). */
    void toggle() override {
        GPIO_PortToggle(base, 1U << pin);
    }

    /**
     * @brief Dopisuje obsługę przerwania danego pinu do pierwszego wolnego slotu tablicy portu.
     * @param portInterrupts Tablica przerwań właściwego portu (`portAInterrupts`..`portEInterrupts`).
     * @param gpio Wskaźnik na obiekt pinu z ustawionym `callbackHandler`.
     *
     * W prostych słowach:
     * Zapisuje pin na „listę nasłuchujących”, dzięki czemu po wykryciu zmiany napięcia
     * przerwanie portu będzie wiedziało, którą funkcję uruchomić.
     */
    void appendInterrupt(Interrupt *portInterrupts, NXP_GPIO* gpio) {
        for (uint32_t i = 0; i < 32; i++) {
            if (portInterrupts[i].callbackHandler == nullptr) {
                portInterrupts[i].callbackHandler = gpio->callbackHandler;
                portInterrupts[i].mask = (1u << gpio->pin);
                break;
            }
        }
    }
};

/**
 * @class NXP_PORT
 * @brief Konfiguracja rejestru `PCR` pojedynczego pinu (multiplekser funkcji alternatywnej, pull, open-drain, slew rate).
 *
 * W prostych słowach:
 * W nowoczesnych mikrokontrolerach jedna nóżka może pełnić nawet 8 różnych funkcji
 * (np. UART, PWM, enkoder, I2C). Ta klasa przełącza „zwrotnicę” (`MUX`) wewnątrz układu,
 * żeby nóżka była połączona z właściwym podsystemem.
 */
class NXP_PORT : halina::PORT {
    PORT_Type* port;               ///< Port (`PORTA`..`PORTE`) lub `nullptr` dla pustego pinu.
    uint8_t pinNumber;             ///< Numer pinu w porcie (0..31).
    uint32_t pinControlRegister = 0; ///< Gotowa wartość do wpisania w rejestr `port->PCR[pinNumber]`.
    uint8_t muxNumber = 0;         ///< Numer funkcji alternatywnej (ALT0..ALT7/8).
public:
    /** @enum OpenDrain Wybór trybu otwartego drenu (wymagany np. dla szyny I2C). */
    enum class OpenDrain : uint32_t {
#ifdef PORT_PCR_ODE
        Disable = PORT_PCR_ODE(0),
        Enable = PORT_PCR_ODE(1)
#else
        Disable = 0u << 5u,
        Enable = 1u << 5u
#endif
    };

    /** @enum Pull Konfiguracja wewnętrznych rezystorów podciągających (pull-up / pull-down). */
    enum class Pull  : uint32_t {
#if defined(PORT_PCR_PE) && defined(PORT_PCR_PS)
        Disable = PORT_PCR_PE(0) | PORT_PCR_PS(0),
        PullDown = PORT_PCR_PE(1) | PORT_PCR_PS(0),
        PullUp = PORT_PCR_PE(1) | PORT_PCR_PS(1),
#else
        Disable = 0b00u,
        PullDown = 0b10,
        PullUp = 0b11
#endif
    };

    /** @enum SlewRate Szybkość narastania zboczy sygnału na wyjściu pinu. */
    enum class SlewRate : uint32_t  {
#ifdef PORT_PCR_SRE
        Fast = PORT_PCR_SRE(0),
        Slow = PORT_PCR_SRE(1)
#else
        Fast = 0u << 2u,
        Slow = 1u << 2u
#endif
    };

    /**
     * @brief Konstruktor składający konfigurację rejestru `PCR` z podanych opcji.
     *
     * W prostych słowach:
     * Przygotowuje „przepis” na ustawienie nóżki (np. „pin PTA12, funkcja 7 dla enkodera,
     * z włączonym rezystorem podciągającym”). Sam zapis do sprzętu następuje dopiero w `setMux()`.
     */
    NXP_PORT(PORT_Type* port, uint8_t pinNumber, uint8_t muxNumber, Pull pull = Pull::Disable, OpenDrain openDrain = OpenDrain::Disable, SlewRate slewRate = SlewRate::Fast )
            : port(port), pinNumber(pinNumber), pinControlRegister(uint32_t(pull) | uint32_t(openDrain) | uint32_t(slewRate) | PORT_PCR_MUX(muxNumber)), muxNumber(muxNumber)  { }

    /**
     * @brief Sprawdza, czy port nie jest pusty (`nullptr`), i włącza dla niego sygnał zegarowy.
     * @return `true`, jeśli port jest poprawny; `false` dla pustego pinu.
     */
    bool checkPort(){
        if(port != nullptr){
            if (port == PORTA) {
                CLOCK_EnableClock(kCLOCK_PortA);
            } else if (port == PORTB) {
                CLOCK_EnableClock(kCLOCK_PortB);
            } else if (port == PORTC) {
                CLOCK_EnableClock(kCLOCK_PortC);
            } else if (port == PORTD) {
                CLOCK_EnableClock(kCLOCK_PortD);
            } else if (port == PORTE) {
                CLOCK_EnableClock(kCLOCK_PortE);
            }
            return true;
        }
        return false;
    }

    /**
     * @brief Zwraca referencję do „pustego” obiektu `NXP_PORT` (placeholder dla nieużywanego pinu).
     */
    static NXP_PORT& getEmptyPort(){
        static NXP_PORT port = {nullptr, 0, 0};
        return port;
    }

    /**
     * @brief Włącza zegar portu i wpisuje przygotowaną wartość do rejestru `PCR[pinNumber]`.
     *
     * W prostych słowach:
     * Faktycznie przełącza nóżkę na wybraną funkcję (np. PWM, UART albo I2C).
     */
    void setMux() override {
        if(checkPort()) {
            port->PCR[pinNumber] = pinControlRegister;
        }
    }
};