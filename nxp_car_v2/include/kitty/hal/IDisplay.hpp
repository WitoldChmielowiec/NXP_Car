/**
 * @file IDisplay.hpp
 * @brief Interfejs tekstowego wyświetlacza OLED (panel I2C typu SSD1306/SH1106).
 *
 * W prostych słowach:
 * Sterownik traktuje panel 128×64 pikseli jak zwykły ekran tekstowy: 21 kolumn i 8 wierszy
 * znaków w czcionce 6×8. Aplikacja ustawia kursor, wypisuje tekst, a na końcu kazuje
 * wysłać gotowy obraz na ekran.
 */

#pragma once

#include <cstdint>

namespace kitty {

/**
 * @class IDisplay
 * @brief Abstrakcja tekstowego wyświetlacza OLED (panel I2C klasy SSD1306/SH1106).
 *
 * W prostych słowach:
 * Kierowca steruje wyświetlaczem jak zwykłym terminalem tekstowym: czcionka 6×8 na panelu
 * 128×64 daje siatkę 21 kolumn × 8 wierszy (8 wierszy × 8 px = 64 px wysokości).
 */
class IDisplay {
public:
    virtual ~IDisplay() = default;

    static constexpr uint8_t kWidth   = 128; ///< Szerokość panelu w pikselach.
    static constexpr uint8_t kHeight  = 64;  ///< Wysokość panelu w pikselach.
    static constexpr uint8_t kColumns = 21;  ///< Liczba kolumn znaków (czcionka 6×8).
    static constexpr uint8_t kRows    = 8;   ///< Liczba wierszy znaków.

    /**
     * @brief Inicjalizuje wyświetlacz i wysyła sekwencję startową po I2C.
     *
     * W prostych słowach:
     * Budzi panel i przygotowuje go do rysowania tekstu.
     */
    virtual void init() = 0;

    /**
     * @brief Czyści bufor tekstu (ekran wypełnia się pustymi znakami).
     */
    virtual void clear() = 0;

    /**
     * @brief Przenosi kursor tekstu na pozycję (kolumna, wiersz).
     * @param column Numer kolumny (0..`kColumns - 1`); wartości poza zakresem są przycinane.
     * @param row Numer wiersza (0..`kRows - 1`); wartości poza zakresem są przycinane.
     *
     * W prostych słowach:
     * Ustawia „miejsce pisania” na ekranie, tak jak w zwykłym edytorze tekstu.
     */
    virtual void setCursor(uint8_t column, uint8_t row) = 0;

    /**
     * @brief Wpisuje zakończony zerem łańcuch tekstu od bieżącej pozycji kursora.
     * @param text Wskaźnik do łańcucha znaków zakończonego `'\0'`.
     *
     * Znak `'\n'` przenosi kursor na początek następnego wiersza, a tekst zawija się
     * po przekroczeniu `kColumns`. W prostych słowach: „napisz ten napis na ekranie”.
     */
    virtual void print(const char* text) = 0;

    /**
     * @brief Wysyła bufor tekstu na panel przez I2C.
     *
     * W prostych słowach:
     * Funkcja `print()` tylko zapisuje tekst w pamięci — dopiero `show()` sprawia,
     * że napis pojawia się fizycznie na ekranie.
     */
    virtual void show() = 0;
};

} // namespace kitty
