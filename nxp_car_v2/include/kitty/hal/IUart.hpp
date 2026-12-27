/**
 * @file IUart.hpp
 * @brief Interfejs asynchronicznego portu szeregowego UART z odbiorem sterowanym przerwaniami.
 *
 * W prostych słowach:
 * UART to „rura” do wysyłania i odbierania bajtów (np. do komunikacji z komputerem
 * albo modułem Bluetooth). Wysyłanie jest proste, a odbiór działa w tle — kiedy przyjdzie
 * nowy bajt, sterownik sam wywołuje wcześniej podaną funkcję zwrotną.
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace kitty {

/**
 * @class IUart
 * @brief Asynchroniczny port szeregowy. Odbiór jest oparty na przerwaniach i przekazywany do callbacku.
 *
 * W prostych słowach:
 * Potrafi wysyłać bajty oraz odbierać je „w tle”. Aplikacja rejestruje funkcję zwrotną,
 * która zostanie wywołana dla każdego odebranego bajtu.
 */
class IUart {
public:
    /**
     * @brief Typ funkcji zwrotnej wywoływanej przy każdym odebranym bajcie.
     * @param context Wskaźnik do dowolnych danych przekazanych razem z callbackiem.
     * @param byte Odebrany bajt.
     */
    using RxCallback = void (*)(void* context, uint8_t byte);

    virtual ~IUart() = default;

    /**
     * @brief Inicjalizuje piny, prędkość transmisji oraz przerwania odbioru UART.
     */
    virtual void init() = 0;

    /**
     * @brief Wysyła pojedynczy bajt.
     * @param byte Bajt do wysłania.
     */
    virtual void write(uint8_t byte) = 0;

    /**
     * @brief Wysyła bufor bajtów.
     * @param data Wskaźnik do danych do wysłania.
     * @param length Liczba bajtów do wysłania.
     */
    virtual void write(const uint8_t* data, std::size_t length) = 0;

    /**
     * @brief Rejestruje funkcję zwrotną wywoływaną dla każdego odebranego bajtu.
     * @param callback Funkcja wywoływana przy odbiorze bajtu (może być `nullptr`, aby wyłączyć).
     * @param context Wskaźnik przekazywany do funkcji zwrotnej przy każdym wywołaniu.
     *
     * W prostych słowach:
     * „Kiedy przyjdzie bajt, wywołaj tę funkcję i podaj jej ten kontekst”.
     */
    virtual void setRxCallback(RxCallback callback, void* context) = 0;
};

} // namespace kitty
