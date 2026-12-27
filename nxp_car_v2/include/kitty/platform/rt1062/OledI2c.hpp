/**
 * @file OledI2c.hpp
 * @brief Nagłówek sterownika wyświetlacza OLED SSD1306 (128x64) po magistrali I2C.
 *
 * W prostych słowach:
 * Wyświetlacz OLED to mały ekran podłączony dwoma kablami (SCL i SDA). Ten plik opisuje
 * sterownik, który potrafi pisać tekst w siatce 21 znaków × 8 wierszy, rysować znaki
 * czcionką 5×7 do bufora 1024 bajtów i wysyłać cały obrazek na ekran.
 */
#pragma once

#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/II2c.hpp"

#include <array>
#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class OledI2c
 * @brief Kompletny sterownik wyświetlacza OLED klasy SSD1306 po I2C (128x64, czcionka 6x8, siatka 21x8).
 *
 * W prostych słowach:
 * Prowadzi bufor tekstu (co ma być napisane w każdym wierszu) i bufor obrazu (czarne/białe
 * piksele). Potrafi wyczyścić ekran, ustawić kursor, dopisać tekst i odświeżyć wyświetlacz.
 * Wszystko poza samym fizycznym wysłaniem danych po I2C jest już zrobione tutaj:
 *  - sekwencja inicjalizacji panelu SSD1306 128x64,
 *  - siatka tekstu (kursor, zawijanie, znak nowej linii),
 *  - rysowanie czcionki 5x7 do bufora 1024 bajtów,
 *  - wysyłanie bufora strona po stronie przez `II2c`.
 *
 * @note Podłączenie: LPI2C1, SCL = GPIO_AD_B1_00, SDA = GPIO_AD_B1_01, adres 0x3C (lub 0x3D).
 */
class OledI2c final : public IDisplay {
public:
    /** @brief Typ bufora obrazu ekranu: 128×64 pikseli / 8 = 1024 bajty (8 stron po 128 bajtów). */
    using Framebuffer = std::array<uint8_t, kWidth * kHeight / 8>;

    /**
     * @brief Konstruktor przypisujący magistralę I2C i adres OLED.
     * @param bus Referencja do magistrali I2C (np. `Lpi2c`).
     * @param i2cAddress Adres 7-bitowy wyświetlacza (domyślnie 0x3C, alternatywnie 0x3D).
     *
     * W prostych słowach:
     * Zapamiętuje, po której szynie I2C i pod jakim adresem znajduje się ekran.
     */
    OledI2c(II2c& bus, uint8_t i2cAddress = 0x3C);

    /** @brief Inicjalizuje magistralę I2C, wysyła sekwencję startową panelu, czyści ekran i go odświeża. */
    void init() override;
    /** @brief Czyści bufor tekstu i obrazu oraz ustawia kursor na (0, 0). */
    void clear() override;
    /**
     * @brief Ustawia pozycję kursora tekstu.
     * @param column Kolumna 0..20 (przycinana do zakresu siatki).
     * @param row Wiersz 0..7 (przycinany do zakresu siatki).
     *
     * W prostych słowach:
     * Przesuwa miejsce, w którym pojawi się następny pisany znak.
     */
    void setCursor(uint8_t column, uint8_t row) override;
    /**
     * @brief Zapisuje tekst od bieżącego kursora.
     * @param text Wskaźnik do tekstu zakończonego zerem (nullptr jest ignorowany).
     *
     * W prostych słowach:
     * Wpisuje kolejne znaki do bufora tekstu; znak `\n` przenosi kursor na początek
     * następnego wiersza, a zbyt długi tekst sam się zawija.
     */
    void print(const char* text) override;
    /** @brief Rysuje siatkę tekstu do bufora obrazu i wysyła wszystkie 8 stron po I2C (odświeża ekran). */
    void show() override;

    /** @brief Zwraca referencję do bufora obrazu 1024 bajtów. */
    const Framebuffer& framebuffer() const { return framebuffer_; }
    /** @brief Zwraca 7-bitowy adres I2C wyświetlacza. */
    uint8_t            i2cAddress() const { return address_; }
    /**
     * @brief Zwraca zawartość tekstową jednego wiersza (do testów na komputerze i debugowania).
     * @param row Numer wiersza 0..7.
     * @return Wskaźnik do tekstu wiersza albo `nullptr`, gdy numer wiersza jest poza zakresem.
     */
    const char*        rowText(uint8_t row) const;

private:
    /**
     * @brief Wpisuje pojedynczy znak w pozycji kursora (z zawijaniem na początek kolejnego wiersza).
     * @param c Znak do zapisania w buforze tekstu.
     */
    void putChar(char c);
    /**
     * @brief Rysuje całą siatkę tekstu do bufora obrazu czcionką 5x7.
     *
     * W prostych słowach:
     * Na nowo buduje obrazek pikseli z bufora znaków — każda litera trafia w odpowiednie
     * miejsce na jednej z 8 stron ekranu.
     */
    void renderText();
    /**
     * @brief Wysyła paczkę bajtów poleceń do wyświetlacza z bajtem sterującym `0x00`.
     * @param commands Wskaźnik do bajtów poleceń.
     * @param length Liczba bajtów poleceń.
     * @return `true`, jeśli wysłanie się udało; `false` przy zbyt długiej paczce lub błędzie I2C.
     *
     * W prostych słowach:
     * Pakuje polecenia w jedną ramkę I2C i wysyła je do ekranu.
     */
    bool sendCommands(const uint8_t* commands, std::size_t length);

    II2c&       bus_;          ///< Magistrala I2C, po której podłączony jest ekran.
    uint8_t     address_;      ///< 7-bitowy adres I2C wyświetlacza.
    std::array<std::array<char, kColumns + 1>, kRows> buffer_{}; ///< Bufor tekstu: 8 wierszy × (21 znaków + `\0`).
    Framebuffer framebuffer_{}; ///< Bufor obrazu ekranu (1024 bajty, 8 stron po 128 bajtów).
    uint8_t     column_ = 0;   ///< Aktualna kolumna kursora tekstu (0..20).
    uint8_t     row_    = 0;   ///< Aktualny wiersz kursora tekstu (0..7).
};

} // namespace kitty::rt1062
