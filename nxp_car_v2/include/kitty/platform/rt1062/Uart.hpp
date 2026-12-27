/**
 * @file Uart.hpp
 * @brief Nagłówek sterownika portu szeregowego UART (LPUART) dla RT1062.
 *
 * W prostych słowach:
 * UART to sposób rozmowy autka z komputerem (np. do wysyłania danych debugowania).
 * Ta klasa opisuje port LPUART; na razie jest zaślepką, która „wyrzuca” wysyłane bajty
 * do kosza, a odbierane bajty można podawać ręcznie w symulacji.
 */
#pragma once

#include "kitty/hal/IUart.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class Uart
 * @brief Port LPUART. Zaślepka (STUB): odrzuca wysyłane bajty; odbiór wywoływany ręcznie przez `simulateRx()`.
 *
 * W prostych słowach:
 * Zapisuje nazwę portu i prędkość transmisji, pamięta funkcję do obsługi odebranych bajtów,
 * ale jeszcze nie rozmawia z prawdziwym sprzętem.
 * @todo(hw) Zaimplementować inicjalizację LPUART (prędkość, multiplekser pinów), zapis do TX FIFO
 *       oraz przerwanie odbioru przekazujące bajty do zarejestrowanej funkcji zwrotnej.
 */
class Uart final : public IUart {
public:
    /**
     * @brief Konstruktor opisujący port UART.
     * @param label Nazwa/opis portu (np. piny z `Pins.hpp`).
     * @param baudRate Prędkość transmisji w bodach.
     *
     * W prostych słowach:
     * Zapamiętuje nazwę portu i prędkość, z jaką ma pracować.
     */
    Uart(const char* label, uint32_t baudRate);

    /** @brief Konfiguruje port LPUART (obecnie zaślepka — nic nie robi). */
    void init() override;
    /**
     * @brief Wysyła jeden bajt po UART.
     * @param byte Bajt do wysłania.
     *
     * W prostych słowach:
     * Na razie nic nie wysyła — bajt trafia do „kosza”.
     */
    void write(uint8_t byte) override;
    /**
     * @brief Wysyła po kolei bufor bajtów po UART.
     * @param data Wskaźnik do bufora danych (nullptr jest ignorowany).
     * @param length Liczba bajtów do wysłania.
     */
    void write(const uint8_t* data, std::size_t length) override;
    /**
     * @brief Rejestruje funkcję zwrotną wywoływaną po odebraniu bajtu.
     * @param callback Funkcja `(context, byte)` wywoływana dla każdego odebranego bajtu.
     * @param context Wskaźnik kontekstu przekazywany do funkcji zwrotnej.
     */
    void setRxCallback(RxCallback callback, void* context) override;

    /**
     * @brief Pomocnik symulacji na komputerze: wstrzykuje odebrany bajt i wywołuje funkcję zwrotną.
     * @param byte Symulowany odebrany bajt.
     */
    void simulateRx(uint8_t byte);

private:
    const char* label_;             ///< Nazwa/opis portu UART.
    uint32_t    baudRate_;          ///< Prędkość transmisji w bodach.
    RxCallback  rxCallback_ = nullptr; ///< Funkcja zwrotna odbioru (lub `nullptr`).
    void*       rxContext_  = nullptr; ///< Kontekst przekazywany do funkcji zwrotnej odbioru.
};

} // namespace kitty::rt1062
