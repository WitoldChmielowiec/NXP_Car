/**
 * @file Lpi2c.cpp
 * @brief Implementacja zaślepki sterownika magistrali I2C (LPI2C1) dla RT1062.
 *
 * W prostych słowach:
 * Na razie te funkcje nic nie wysyłają po prawdziwej szynie I2C — zapis zawsze kończy
 * się „sukcesem”, żeby wyświetlacz i reszta programu mogły działać w symulacji.
 */
#include "kitty/platform/rt1062/Lpi2c.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zapisuje piny SCL/SDA i prędkość magistrali.
 * @param sclPad Nazwa pinu zegara SCL.
 * @param sdaPad Nazwa pinu danych SDA.
 * @param speedHz Prędkość magistrali w hercach.
 */
Lpi2c::Lpi2c(const char* sclPad, const char* sdaPad, uint32_t speedHz)
    : sclPad_(sclPad), sdaPad_(sdaPad), speedHz_(speedHz) {}

/**
 * @brief Konfiguruje piny i kontroler LPI2C1.
 *
 * Zaślepka: nic nie robi.
 * @todo(hw) Skonfigurować IOMUXC dla LPI2C1 SCL/SDA (otwarty dren, pull-upy), ustawić
 *       dzielnik zegara pod `speedHz_` i włączyć LPI2C1 w trybie master.
 *       Ścieżka w SDK: `LPI2C_MasterInit(...)`; szczegóły w `docs/DRIVERS.md`.
 */
void Lpi2c::init() {
    // TODO(hw): skonfigurować IOMUXC dla LPI2C1 SCL/SDA (otwarty dren, pull-upy), ustawić
    //           dzielnik zegara dla speedHz_, włączyć LPI2C1 master.
    //           Ścieżka SDK: LPI2C_MasterInit(...); patrz docs/DRIVERS.md.
}

/**
 * @brief Wysyła bufor bajtów do urządzenia I2C.
 * @param address 7-bitowy adres urządzenia slave.
 * @param data Wskaźnik do danych do wysłania.
 * @param length Liczba bajtów do wysłania.
 * @return Zawsze `true` (zaślepka udaje, że każdy transfer się udał).
 *
 * W prostych słowach:
 * Prawdziwej transmisji jeszcze nie ma — parametry są ignorowane, a funkcja tylko
 * potwierdza sukces, żeby wyższe warstwy programu działały na komputerze.
 */
bool Lpi2c::write(uint8_t address, const uint8_t* data, std::size_t length) {
    (void)address;
    (void)data;
    (void)length;
    // TODO(hw): LPI2C_MasterStart(..., kLPI2C_Write) + LPI2C_MasterSend() dla każdego bajtu
    //           + LPI2C_MasterStop(); zwracać false przy NACK/timeoucie.
    // ZAŚLEPKA: udawać, że każdy transfer się udał, żeby wyższe warstwy działały na komputerze.
    return true;
}

} // namespace kitty::rt1062
