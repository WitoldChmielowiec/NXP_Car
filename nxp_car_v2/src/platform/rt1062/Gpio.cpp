/**
 * @file Gpio.cpp
 * @brief Implementacja programowej zaślepki pinu GPIO dla RT1062.
 *
 * W prostych słowach:
 * Zamiast ustawiać prawdziwe rejestry mikrokontrolera, te funkcje tylko zapisują
 * i odczytują stan w pamięci programu. Dzięki temu reszta kodu może korzystać z pinów
 * także w symulacji na komputerze.
 */
#include "kitty/platform/rt1062/Gpio.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zapisuje opis pinu i ustawia początkowy poziom wejścia.
 * @param padName Nazwa fizycznego pada/pinu.
 * @param output `true`, jeśli pin ma być wyjściem.
 * @param pullUp `true`, jeśli włączony jest wewnętrzny rezystor podciągający.
 *
 * W prostych słowach:
 * Poziom wejścia startuje zgodnie z pull-upem — przy włączonym podciąganiu jest wysoki,
 * bez niego niski.
 */
Gpio::Gpio(const char* padName, bool output, bool pullUp)
    : padName_(padName), output_(output), pullUp_(pullUp), inputLevel_(pullUp) {}

/**
 * @brief Inicjalizuje pin w sprzęcie.
 *
 * Zaślepka: nic nie robi.
 * @todo(hw) Ustawić multiplekser pada IOMUXC na GPIO, skonfigurować kierunek i pull-up
 *       oraz w razie potrzeby wyzerować/ustawić rejestr danych wyjściowych.
 */
void Gpio::init() {
    // TODO(hw): ustawić IOMUXC pad mux na GPIO, skonfigurować kierunek i pull-up,
    //           w razie potrzeby wyczyścić/ustawić rejestr danych wyjściowych.
}

/**
 * @brief Ustawia stan logiczny pinu wyjściowego (w pamięci programu).
 * @param high `true` = stan wysoki, `false` = stan niski.
 *
 * W prostych słowach:
 * Pin wejściowy ignoruje zapis, a wyjściowy zapamiętuje nową wartość.
 */
void Gpio::write(bool high) {
    if (!output_) return;
    outputLevel_ = high;
    // TODO(hw): wysterować pad przez GPIOx->DR / DR_SET / DR_CLEAR.
}

/**
 * @brief Odczytuje aktualny stan pinu.
 * @return Stan wyjścia dla pinu wyjściowego albo symulowany poziom wejścia dla wejścia.
 *
 * W prostych słowach:
 * Zwraca ostatnio zapamiętaną wartość odpowiednio wyjścia lub wejścia.
 */
bool Gpio::read() {
    // TODO(hw): odczytać GPIOx->PSR dla pinów wejściowych.
    return output_ ? outputLevel_ : inputLevel_;
}

/**
 * @brief Przełącza stan pinu wyjściowego na przeciwny.
 *
 * W prostych słowach:
 * Zamienia 0 na 1 albo 1 na 0 (dla wejścia nic nie robi, bo `write()` je ignoruje).
 */
void Gpio::toggle() {
    write(!outputLevel_);
}

} // namespace kitty::rt1062
