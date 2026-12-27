/**
 * @file OledI2c.cpp
 * @brief Implementacja sterownika wyświetlacza OLED SSD1306 (128x64) po I2C.
 *
 * W prostych słowach:
 * Zawiera czcionkę 5x7, sekwencję startową ekranu, bufor tekstu i bufor obrazu.
 * Pisanie tekstu trafia najpierw do bufora znaków, potem jest rysowane piksel po pikselu
 * do bufora obrazu, a na końcu wysyłane strona po stronie na wyświetlacz po I2C.
 */
#include "kitty/platform/rt1062/OledI2c.hpp"

#include <algorithm>
#include <cstring>

namespace kitty::rt1062 {

namespace {

/**
 * @brief Klasyczna czcionka 5x7 dla znaków ASCII 32..126, po 5 bajtów kolumn na znak.
 *
 * Bit 0 każdego bajtu to górny wiersz pikseli; szósta kolumna jest pusta jako odstęp
 * między znakami.
 */
constexpr uint8_t kFont5x7[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // '!'
    {0x00, 0x07, 0x00, 0x07, 0x00}, // '"'
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // '#'
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // '$'
    {0x23, 0x13, 0x08, 0x64, 0x62}, // '%'
    {0x36, 0x49, 0x55, 0x22, 0x50}, // '&'
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '\''
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // '('
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // ')'
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // '*'
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // '+'
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ','
    {0x08, 0x08, 0x08, 0x08, 0x08}, // '-'
    {0x00, 0x60, 0x60, 0x00, 0x00}, // '.'
    {0x20, 0x10, 0x08, 0x04, 0x02}, // '/'
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // '0'
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // '1'
    {0x42, 0x61, 0x51, 0x49, 0x46}, // '2'
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // '3'
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // '4'
    {0x27, 0x45, 0x45, 0x45, 0x39}, // '5'
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // '6'
    {0x01, 0x71, 0x09, 0x05, 0x03}, // '7'
    {0x36, 0x49, 0x49, 0x49, 0x36}, // '8'
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // '9'
    {0x00, 0x36, 0x36, 0x00, 0x00}, // ':'
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ';'
    {0x00, 0x08, 0x14, 0x22, 0x41}, // '<'
    {0x14, 0x14, 0x14, 0x14, 0x14}, // '='
    {0x41, 0x22, 0x14, 0x08, 0x00}, // '>'
    {0x02, 0x01, 0x51, 0x09, 0x06}, // '?'
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // '@'
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 'A'
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // 'B'
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // 'C'
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 'D'
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // 'E'
    {0x7F, 0x09, 0x09, 0x01, 0x01}, // 'F'
    {0x3E, 0x41, 0x41, 0x51, 0x32}, // 'G'
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 'H'
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // 'I'
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // 'J'
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // 'K'
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // 'L'
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, // 'M'
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 'N'
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 'O'
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // 'P'
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 'Q'
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // 'R'
    {0x46, 0x49, 0x49, 0x49, 0x31}, // 'S'
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // 'T'
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 'U'
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 'V'
    {0x7F, 0x20, 0x18, 0x20, 0x7F}, // 'W'
    {0x63, 0x14, 0x08, 0x14, 0x63}, // 'X'
    {0x03, 0x04, 0x78, 0x04, 0x03}, // 'Y'
    {0x61, 0x51, 0x49, 0x45, 0x43}, // 'Z'
    {0x00, 0x00, 0x7F, 0x41, 0x41}, // '['
    {0x02, 0x04, 0x08, 0x10, 0x20}, // '\\'
    {0x41, 0x41, 0x7F, 0x00, 0x00}, // ']'
    {0x04, 0x02, 0x01, 0x02, 0x04}, // '^'
    {0x40, 0x40, 0x40, 0x40, 0x40}, // '_'
    {0x00, 0x01, 0x02, 0x04, 0x00}, // '`'
    {0x20, 0x54, 0x54, 0x54, 0x78}, // 'a'
    {0x7F, 0x48, 0x44, 0x44, 0x38}, // 'b'
    {0x38, 0x44, 0x44, 0x44, 0x20}, // 'c'
    {0x38, 0x44, 0x44, 0x48, 0x7F}, // 'd'
    {0x38, 0x54, 0x54, 0x54, 0x18}, // 'e'
    {0x08, 0x7E, 0x09, 0x01, 0x02}, // 'f'
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, // 'g'
    {0x7F, 0x08, 0x04, 0x04, 0x78}, // 'h'
    {0x00, 0x44, 0x7D, 0x40, 0x00}, // 'i'
    {0x20, 0x40, 0x44, 0x3D, 0x00}, // 'j'
    {0x7F, 0x10, 0x28, 0x44, 0x00}, // 'k'
    {0x00, 0x41, 0x7F, 0x40, 0x00}, // 'l'
    {0x7C, 0x04, 0x18, 0x04, 0x78}, // 'm'
    {0x7C, 0x08, 0x04, 0x04, 0x78}, // 'n'
    {0x38, 0x44, 0x44, 0x44, 0x38}, // 'o'
    {0x7C, 0x14, 0x14, 0x14, 0x08}, // 'p'
    {0x08, 0x14, 0x14, 0x18, 0x7C}, // 'q'
    {0x7C, 0x08, 0x04, 0x04, 0x08}, // 'r'
    {0x48, 0x54, 0x54, 0x54, 0x20}, // 's'
    {0x04, 0x3F, 0x44, 0x40, 0x20}, // 't'
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 'u'
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 'v'
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 'w'
    {0x44, 0x28, 0x10, 0x28, 0x44}, // 'x'
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 'y'
    {0x44, 0x64, 0x54, 0x4C, 0x44}, // 'z'
    {0x00, 0x08, 0x36, 0x41, 0x00}, // '{'
    {0x00, 0x00, 0x7F, 0x00, 0x00}, // '|'
    {0x00, 0x41, 0x36, 0x08, 0x00}, // '}'
    {0x08, 0x04, 0x08, 0x10, 0x08}, // '~'
};

/** @brief Sekwencja inicjalizacji wyświetlacza SSD1306 128x64. */
constexpr uint8_t kOledInitSequence[] = {
    0xAE,       // wyświetlacz wyłączony
    0x20, 0x00, // tryb adresowania poziomego
    0xB0,       // początek strony 0
    0xC8,       // remapowanie kierunku skanowania COM
    0x00,       // niska kolumna 0
    0x10,       // wysoka kolumna 0
    0x40,       // linia startowa ekranu 0
    0x81, 0x7F, // kontrast
    0xA1,       // remapowanie segmentów
    0xA6,       // ekran normalny (nieodwrócony)
    0xA8, 0x3F, // współczynnik multipleksowania 64
    0xA4,       // ekran podąża za pamięcią RAM
    0xD3, 0x00, // przesunięcie ekranu 0
    0xD5, 0x80, // dzielnik zegara
    0xD9, 0xF1, // okres pre-charge
    0xDA, 0x12, // konfiguracja pinów COM
    0xDB, 0x40, // poziom odcięcia VCOMH
    0x8D, 0x14, // włączenie pompki ładunkowej
    0xAF,       // wyświetlacz włączony
};

} // namespace

/**
 * @brief Zapisuje magistralę I2C i adres wyświetlacza.
 * @param bus Referencja do magistrali I2C.
 * @param i2cAddress 7-bitowy adres wyświetlacza.
 */
OledI2c::OledI2c(II2c& bus, uint8_t i2cAddress) : bus_(bus), address_(i2cAddress) {}

/**
 * @brief Inicjalizuje wyświetlacz: uruchamia I2C, wysyła sekwencję startową, czyści i odświeża ekran.
 *
 * W prostych słowach:
 * Budzi ekran, ustawia jego parametry pracy i pokazuje pusty ekran.
 */
void OledI2c::init() {
    bus_.init();
    sendCommands(kOledInitSequence, sizeof(kOledInitSequence));
    clear();
    show();
}

/**
 * @brief Czyści bufor tekstu (spacje) i bufor obrazu (zera) oraz ustawia kursor na początku.
 */
void OledI2c::clear() {
    for (auto& row : buffer_) {
        row.fill(' ');
        row[kColumns] = '\0';
    }
    framebuffer_.fill(0);
    column_ = 0;
    row_    = 0;
}

/**
 * @brief Ustawia pozycję kursora tekstu z przycięciem do zakresu siatki.
 * @param column Żądana kolumna (przycinana do 0..20).
 * @param row Żądany wiersz (przycinany do 0..7).
 */
void OledI2c::setCursor(uint8_t column, uint8_t row) {
    column_ = std::min<uint8_t>(column, kColumns - 1);
    row_    = std::min<uint8_t>(row, kRows - 1);
}

/**
 * @brief Wpisuje tekst do bufora tekstu od bieżącego kursora.
 * @param text Tekst zakończony zerem (nullptr jest ignorowany).
 *
 * W prostych słowach:
 * Znak `\n` przenosi kursor na początek następnego wiersza, a zwykłe znaki są dopisywane
 * po kolei (z zawijaniem po przekroczeniu 21 kolumn).
 */
void OledI2c::print(const char* text) {
    if (text == nullptr) return;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p == '\n') {
            column_ = 0;
            row_    = static_cast<uint8_t>(std::min<uint8_t>(row_ + 1, kRows - 1));
        } else {
            putChar(*p);
        }
    }
}

/**
 * @brief Zapisuje jeden znak w buforze tekstu na pozycji kursora.
 * @param c Znak do zapisania.
 *
 * W prostych słowach:
 * Gdy kursor wykroczy za ostatnią kolumnę, sam przeskakuje na początek kolejnego wiersza
 * (z zawinięciem w dół ekranu).
 */
void OledI2c::putChar(char c) {
    if (column_ >= kColumns) {
        column_ = 0;
        row_    = static_cast<uint8_t>((row_ + 1) % kRows);
    }
    buffer_[row_][column_] = c;
    ++column_;
}

/**
 * @brief Rysuje bufor tekstu do bufora obrazu czcionką 5x7.
 *
 * W prostych słowach:
 * Zeruje obraz, a potem dla każdego znaku kopiuje 5 bajtów jego kolumn do właściwego
 * miejsca na odpowiedniej stronie ekranu (jeden wiersz tekstu = jedna strona 8 pikseli).
 */
void OledI2c::renderText() {
    framebuffer_.fill(0);

    // Każdy wiersz tekstu to dokładnie jedna strona 8 pikseli, więc wiersz siatki == strona.
    for (uint8_t row = 0; row < kRows; ++row) {
        for (uint8_t col = 0; col < kColumns; ++col) {
            const unsigned char ch = static_cast<unsigned char>(buffer_[row][col]);
            if (ch < 32 || ch > 126) continue;
            const uint8_t* glyph = kFont5x7[ch - 32];
            const std::size_t pageOffset = static_cast<std::size_t>(row) * kWidth;
            const std::size_t xBase      = static_cast<std::size_t>(col) * 6;
            for (std::size_t gx = 0; gx < 5; ++gx) {
                framebuffer_[pageOffset + xBase + gx] = glyph[gx];
            }
            // Szósta kolumna zostaje zerowa (odstęp między znakami).
        }
    }
}

/**
 * @brief Rysuje tekst i wysyła cały bufor obrazu na wyświetlacz strona po stronie.
 *
 * W prostych słowach:
 * Najpierw przerysowuje znaki na piksele, a potem dla każdej z 8 stron ustawia jej adres
 * i wysyła 128 bajtów danych po I2C.
 */
void OledI2c::show() {
    renderText();

    // Adresowanie stronicowe: ustaw stronę + kolumnę, potem wyślij 128 bajtów danych (bajt sterujący 0x40).
    uint8_t data[1 + kWidth];
    data[0] = 0x40;
    for (uint8_t page = 0; page < kRows; ++page) {
        const uint8_t commands[4] = {0x00, static_cast<uint8_t>(0xB0 | page), 0x00, 0x10};
        bus_.write(address_, commands, sizeof(commands));
        std::memcpy(&data[1], &framebuffer_[static_cast<std::size_t>(page) * kWidth], kWidth);
        bus_.write(address_, data, sizeof(data));
    }
}

/**
 * @brief Wysyła polecenia do wyświetlacza z bajtem sterującym `0x00`.
 * @param commands Wskaźnik do bajtów poleceń.
 * @param length Liczba poleceń do wysłania.
 * @return `true` przy powodzeniu; `false`, gdy paczka przekracza 64 bajty lub I2C zwróci błąd.
 *
 * W prostych słowach:
 * Dokleja na początek bajt `0x00` („to są polecenia, nie dane”) i wysyła całość jednym
 * transferem I2C.
 */
bool OledI2c::sendCommands(const uint8_t* commands, std::size_t length) {
    uint8_t buffer[64];
    if (length + 1 > sizeof(buffer)) return false;
    buffer[0] = 0x00; // strumień poleceń
    std::memcpy(&buffer[1], commands, length);
    return bus_.write(address_, buffer, length + 1);
}

/**
 * @brief Zwraca tekst zapisany w jednym wierszu bufora.
 * @param row Numer wiersza 0..7.
 * @return Wskaźnik do tekstu wiersza lub `nullptr`, gdy wiersz jest poza zakresem.
 */
const char* OledI2c::rowText(uint8_t row) const {
    if (row >= kRows) return nullptr;
    return buffer_[row].data();
}

} // namespace kitty::rt1062
