/**
 * @file Telemetry.cpp
 * @brief Implementacja wysyłania ramek telemetrii i dekodowania komend ASCII z UART.
 *
 * W prostych słowach:
 * Ten plik wysyła do komputera upakowaną ramkę z danymi samochodu, a każdy odebrany bajt
 * UART interpretuje jako klawisz: `'r'`, `'s'`, `'x'` sterują przejazdem, a pozostałe znaki
 * delikatnie zwiększają lub zmniejszają parametry w `Params`.
 */

#include "kitty/app/Telemetry.hpp"

#include <algorithm>

namespace kitty {

/**
 * @brief Konstruktor modułu telemetrii.
 * @param uart Interfejs UART używany do wysyłania i odbierania danych.
 * @param params Referencja do parametrów modyfikowanych komendami ASCII.
 * @param listener Opcjonalny odbiorca komend wyścigowych (`nullptr`, jeśli brak).
 *
 * W prostych słowach:
 * Zapamiętuje port, parametry i odbiorcę komend; połączenie z przerwaniem RX następuje w `init()`.
 */
Telemetry::Telemetry(IUart& uart, Params& params, CommandListener* listener)
    : uart_(uart), params_(params), listener_(listener) {}

/**
 * @brief Podłącza callback odbioru UART (przerwanie RX).
 *
 * W prostych słowach:
 * `Board::init()` już zainicjował UART, więc tutaj tylko rejestrujemy funkcję, która zostanie
 * wywołana przy każdym odebranym bajcie.
 */
void Telemetry::init() {
    // Board::init() zainicjował już UART; tutaj tylko podpinamy przerwanie RX.
    uart_.setRxCallback(&Telemetry::rxCallbackStatic, this);
}

/**
 * @brief Statyczny mostek callbacku UART — przekazuje wywołanie do obiektu `Telemetry`.
 * @param context Wskaźnik do instancji `Telemetry`.
 * @param byte Odebrany bajt.
 */
void Telemetry::rxCallbackStatic(void* context, uint8_t byte) {
    static_cast<Telemetry*>(context)->handleCommand(byte);
}

/**
 * @brief Wysyła ramkę telemetrii jako surowe bajty.
 * @param frame Ramka do wysłania.
 *
 * W prostych słowach:
 * Struktura jest upakowana (pilnuje tego `static_assert` w nagłówku), a zarówno ARM Cortex-M7,
 * jak i x86 są little-endian, więc można ją wysłać bajt po bajcie bez żadnych konwersji.
 */
void Telemetry::send(const TelemetryFrame& frame) {
    // TelemetryFrame jest upakowana (static_assert w nagłówku), a zarówno ARM Cortex-M7,
    // jak i x86 są little-endian, więc strukturę można wysłać bajt po bajcie bez zmian.
    uart_.write(reinterpret_cast<const uint8_t*>(&frame), sizeof(frame));
}

/**
 * @brief Obsługuje jeden odebrany bajt komendy ASCII.
 * @param byte Odebrany znak komendy.
 *
 * W prostych słowach:
 * Najpierw sprawdza, czy obsługa UART jest włączona. Potem w zależności od znaku przekazuje
 * start/stop/reset do `CommandListener` albo zmienia odpowiedni parametr w `Params`
 * (zawsze przycinając wynik do bezpiecznego zakresu).
 */
void Telemetry::handleCommand(uint8_t byte) {
    if (!params_.uartEnabled) return;

    auto addClamped = [](float& field, float delta, float lo, float hi) {
        field = std::clamp(field + delta, lo, hi);
    };

    switch (static_cast<char>(byte)) {
        // Sterowanie przejazdem -> przekazywane do Car
        case 'r':
            if (listener_ != nullptr) listener_->onStartRequested();
            break;
        case 's':
            if (listener_ != nullptr) listener_->onStopRequested();
            break;
        case 'x':
            if (listener_ != nullptr) listener_->onResetRequested();
            break;

        // Strojenie na żywo
        case '+':
            addClamped(params_.targetThrottle, 0.05f, 0.0f, 1.0f);
            break;
        case '-':
            addClamped(params_.targetThrottle, -0.05f, 0.0f, 1.0f);
            break;

        case 'e':
            addClamped(params_.servoDivider, 0.5f, 1.0f, 100.0f);
            break;
        case 'f':
            addClamped(params_.servoDivider, -0.5f, 1.0f, 100.0f);
            break;

        case 'g':
            addClamped(params_.steeringTrim, 0.05f, -1.0f, 1.0f);
            break;
        case 'h':
            addClamped(params_.steeringTrim, -0.05f, -1.0f, 1.0f);
            break;

        case 'k':
            addClamped(params_.lineFilterAlpha, 0.05f, 0.01f, 1.0f);
            break;
        case 'l':
            addClamped(params_.lineFilterAlpha, -0.05f, 0.01f, 1.0f);
            break;

        case 'a':
            addClamped(params_.cornerSpeedGain, 0.002f, 0.0f, 0.1f);
            break;
        case 'b':
            addClamped(params_.cornerSpeedGain, -0.002f, 0.0f, 0.1f);
            break;

        case '9':
            addClamped(params_.patternCorrelationThreshold, 0.01f, 0.0f, 1.0f);
            break;
        case '0':
            addClamped(params_.patternCorrelationThreshold, -0.01f, 0.0f, 1.0f);
            break;

        case '!':
            addClamped(params_.crossingsBrightnessMultiplier, 0.05f, 0.1f, 5.0f);
            break;
        case '@':
            addClamped(params_.crossingsBrightnessMultiplier, -0.05f, 0.1f, 5.0f);
            break;

        case 't':
            params_.telemetryEnabled = !params_.telemetryEnabled;
            break;

        default:
            break;
    }
}

} // namespace kitty
