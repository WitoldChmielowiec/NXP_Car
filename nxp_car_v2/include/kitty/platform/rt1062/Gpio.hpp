/**
 * @file Gpio.hpp
 * @brief Nagłówek sterownika pojedynczego pinu GPIO dla RT1062 (na razie zaślepka programowa).
 *
 * W prostych słowach:
 * Reprezentuje jedną „nóżkę” mikrokontrolera, którą można ustawić jako wyjście (np. dla LED)
 * albo wejście (np. dla przycisku). Obecnie zapamiętuje stan w pamięci programu — prawdziwe
 * ustawianie rejestrów sprzętowych dopiero powstanie.
 */
#pragma once

#include "kitty/hal/IGpio.hpp"

namespace kitty::rt1062 {

/**
 * @class Gpio
 * @brief Linia GPIO dla RT1062. Zaślepka (STUB): przechowuje stan wyjścia w pamięci programu.
 *
 * W prostych słowach:
 * Obiekt pamięta, który fizyczny pin ma reprezentować i czy ma być wyjściem czy wejściem,
 * ale na razie nie dotyka prawdziwego sprzętu — tylko udaje pin, żeby program dało się
 * uruchomić i przetestować na komputerze.
 * @todo(hw) Docelowo skonfigurować multiplekser pada IOMUXC (funkcja GPIO) oraz kierunek
 *       i podciąganie, a potem sterować rejestrami `GPIOx->DR` / `DR_SET` / `DR_CLEAR` / `PSR`.
 */
class Gpio final : public IGpio {
public:
    /**
     * @brief Konstruktor opisujący pin.
     * @param padName Nazwa fizycznego pada/pinu mikrokontrolera (np. z `Pins.hpp`).
     * @param output `true`, jeśli pin ma być wyjściem; `false` dla wejścia.
     * @param pullUp `true`, jeśli wewnętrzny rezystor podciągający ma być włączony.
     *
     * W prostych słowach:
     * Zapisuje, o który pin chodzi i jak ma działać, ale nic jeszcze nie konfiguruje w sprzęcie.
     */
    explicit Gpio(const char* padName, bool output = false, bool pullUp = false);

    /** @brief Inicjalizuje pin w sprzęcie (obecnie zaślepka — nic nie robi). */
    void init() override;
    /**
     * @brief Ustawia stan logiczny na pinie wyjściowym.
     * @param high `true` = stan wysoki (1), `false` = stan niski (0).
     *
     * W prostych słowach:
     * „Włącza” lub „wyłącza” pin wyjściowy. Na pinie wejściowym wywołanie jest ignorowane.
     */
    void write(bool high) override;
    /**
     * @brief Odczytuje aktualny stan pinu.
     * @return `true` dla stanu wysokiego (1), `false` dla niskiego (0).
     *
     * W prostych słowach:
     * Dla wyjścia zwraca ostatnio ustawioną wartość, a dla wejścia — symulowany poziom.
     */
    bool read() override;
    /**
     * @brief Zmienia stan pinu wyjściowego na przeciwny (0→1 lub 1→0).
     *
     * W prostych słowach:
     * „Przełącza” wyjście na odwrotną wartość.
     */
    void toggle() override;

    /**
     * @brief Pomocnik symulacji na komputerze: ustawia poziom odczytywany przez `read()`.
     * @param high Symulowany stan wejścia (`true` = 1, `false` = 0).
     */
    void simulateInput(bool high) { inputLevel_ = high; }

private:
    const char* padName_;           ///< Nazwa fizycznego pada/pinu (informacyjnie).
    bool output_;                   ///< `true`, jeśli pin jest wyjściem; `false` dla wejścia.
    bool pullUp_;                   ///< `true`, jeśli włączono wewnętrzny rezystor podciągający.
    bool outputLevel_ = false;      ///< Ostatnio ustawiony stan wyjścia (0/1).
    bool inputLevel_  = true;       ///< Symulowany poziom wejścia (domyślnie pull-up; przyciski aktywne nisko).
};

} // namespace kitty::rt1062
