/**
 * @file Lpi2c.hpp
 * @brief Nagłówek sterownika magistrali I2C (LPI2C1) dla RT1062.
 *
 * W prostych słowach:
 * To „dwupinowa linia rozmowy” z urządzeniami takimi jak wyświetlacz OLED — jedna nóżka
 * to zegar (SCL), druga to dane (SDA). Ta klasa opisuje parametry połączenia, ale na razie
 * jest zaślepką i udaje, że każdy zapis się udał.
 */
#pragma once

#include "kitty/hal/II2c.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class Lpi2c
 * @brief Master LPI2C1 (OLED na GPIO_AD_B1_00 SCL / GPIO_AD_B1_01 SDA, 400 kHz).
 *
 * W prostych słowach:
 * Sterownik magistrali I2C, do której podłączony jest wyświetlacz OLED.
 * Zaślepka: przyjmuje zapisy i zwraca `true` (sukces). Prawdziwy transfer dopiero powstanie.
 * @note Kroki integracji z SDK opisuje `docs/DRIVERS.md`.
 * @todo(hw) Zaimplementować prawdziwy transfer po I2C (LPI2C_MasterInit, start, wysyłka, stop).
 */
class Lpi2c final : public II2c {
public:
    /**
     * @brief Konstruktor zapisujący piny SCL/SDA oraz prędkość magistrali.
     * @param sclPad Nazwa pinu zegara SCL.
     * @param sdaPad Nazwa pinu danych SDA.
     * @param speedHz Prędkość magistrali w hercach (domyślnie 400000 = 400 kHz).
     *
     * W prostych słowach:
     * Zapamiętuje, które nóżki pełnią rolę SCL i SDA oraz z jaką prędkością ma pracować I2C.
     */
    Lpi2c(const char* sclPad, const char* sdaPad, uint32_t speedHz = 400000);

    /** @brief Konfiguruje piny i kontroler LPI2C1 (obecnie zaślepka — nic nie robi). */
    void init() override;
    /**
     * @brief Wysyła dane do urządzenia o podanym adresie 7-bitowym.
     * @param address Adres 7-bitowy urządzenia slave (np. 0x3C dla OLED).
     * @param data Wskaźnik do bufora bajtów do wysłania.
     * @param length Liczba bajtów do wysłania.
     * @return `true` po udanym zapisie; obecnie zaślepka zawsze zwraca `true`.
     *
     * W prostych słowach:
     * Wysyła paczkę bajtów po linii I2C. Na razie nic nie wysyła naprawdę i zawsze
     * udaje, że się udało, żeby program działał w symulacji na komputerze.
     */
    bool write(uint8_t address, const uint8_t* data, std::size_t length) override;

    /** @brief Zwraca nazwę pinu SCL. */
    const char* sclPad() const { return sclPad_; }
    /** @brief Zwraca nazwę pinu SDA. */
    const char* sdaPad() const { return sdaPad_; }
    /** @brief Zwraca prędkość magistrali w hercach. */
    uint32_t    speedHz() const { return speedHz_; }

private:
    const char* sclPad_;      ///< Nazwa pinu zegara SCL.
    const char* sdaPad_;      ///< Nazwa pinu danych SDA.
    uint32_t    speedHz_;     ///< Prędkość magistrali w hercach.
};

} // namespace kitty::rt1062
