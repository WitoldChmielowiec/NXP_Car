/**
 * @file Uart.cpp
 * @brief Implementacja zaślepki portu szeregowego UART (LPUART) dla RT1062.
 *
 * W prostych słowach:
 * Wysyłane bajty na razie są odrzucane, a odbierane można wstrzykiwać ręcznie funkcją
 * `simulateRx()`, która wywołuje zarejestrowaną funkcję zwrotną.
 */
#include "kitty/platform/rt1062/Uart.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zapisuje nazwę portu i prędkość transmisji.
 * @param label Nazwa/opis portu.
 * @param baudRate Prędkość transmisji w bodach.
 */
Uart::Uart(const char* label, uint32_t baudRate)
    : label_(label), baudRate_(baudRate) {}

/**
 * @brief Konfiguruje port LPUART.
 *
 * Zaślepka: nic nie robi.
 * @todo(hw) Zainicjalizować LPUART (zegar, `baudRate_`, multiplekser pinów, TX FIFO,
 *       przerwanie odbioru).
 */
void Uart::init() {
    // TODO(hw): zainicjalizować LPUART (zegar, baudRate_, multiplekser pinów, TX FIFO, przerwanie RX).
}

/**
 * @brief Wysyła jeden bajt po UART.
 * @param byte Bajt do wysłania.
 *
 * Zaślepka: bajt jest ignorowany (nie trafia do sprzętu).
 * @todo(hw) Wpisać bajt do TX FIFO LPUART (albo kanału DMA).
 */
void Uart::write(uint8_t byte) {
    (void)byte;
    // TODO(hw): wcisnąć bajt do TX FIFO LPUART (albo kanału DMA).
}

/**
 * @brief Wysyła po kolei bufor bajtów.
 * @param data Wskaźnik do bufora danych (nullptr jest ignorowany).
 * @param length Liczba bajtów do wysłania.
 *
 * W prostych słowach:
 * Wywołuje `write()` dla każdego bajtu po kolei.
 */
void Uart::write(const uint8_t* data, std::size_t length) {
    if (data == nullptr) return;
    for (std::size_t i = 0; i < length; ++i) write(data[i]);
}

/**
 * @brief Rejestruje funkcję zwrotną odbioru danych.
 * @param callback Funkcja `(context, byte)` wywoływana dla każdego odebranego bajtu.
 * @param context Wskaźnik kontekstu przekazywany do funkcji.
 */
void Uart::setRxCallback(RxCallback callback, void* context) {
    rxCallback_ = callback;
    rxContext_  = context;
}

/**
 * @brief Wstrzykuje odebrany bajt w symulacji i wywołuje funkcję zwrotną (jeśli ustawiona).
 * @param byte Symulowany odebrany bajt.
 */
void Uart::simulateRx(uint8_t byte) {
    if (rxCallback_ != nullptr) rxCallback_(rxContext_, byte);
}

} // namespace kitty::rt1062
