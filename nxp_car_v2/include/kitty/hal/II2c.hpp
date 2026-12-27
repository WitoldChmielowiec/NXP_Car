/**
 * @file II2c.hpp
 * @brief Interfejs blokującego magistrali I2C (master) do komunikacji z urządzeniami peryferyjnymi.
 *
 * W prostych słowach:
 * I2C to dwuprzewodowa „szyna” (SDA + SCL), po której mikrokontroler rozmawia z innymi
 * układami (np. wyświetlaczem OLED). Każde urządzenie ma swój 7-bitowy adres, a ten
 * interfejs pozwala wysłać do niego bajty. Na RT1062 korzysta z kontrolera LPI2C1.
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace kitty {

/**
 * @class II2c
 * @brief Blokujący interfejs magistrali I2C w trybie master (LPI2C1 na RT1062).
 *
 * W prostych słowach:
 * Wysyłanie danych jest blokujące — funkcja czeka, aż transmisja się zakończy,
 * i zwraca informację, czy udało się poprawnie wysłać wszystkie bajty.
 */
class II2c {
public:
    virtual ~II2c() = default;

    /**
     * @brief Inicjalizuje kontroler I2C i piny magistrali.
     */
    virtual void init() = 0;

    /**
     * @brief Wysyła `length` bajtów do 7-bitowego urządzenia pod adresem `address`.
     * @param address 7-bitowy adres urządzenia slave.
     * @param data Wskaźnik do bufora danych do wysłania.
     * @param length Liczba bajtów do wysłania.
     * @return `true` w przypadku powodzenia, `false` przy błędzie transmisji.
     *
     * W prostych słowach:
     * „Wyślij te bajty do urządzenia o tym adresie i powiedz, czy się udało”.
     */
    virtual bool write(uint8_t address, const uint8_t* data, std::size_t length) = 0;
};

} // namespace kitty
