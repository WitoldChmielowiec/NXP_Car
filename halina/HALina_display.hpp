/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina 7 segment display driver
 *
 */

/**
 * @file HALina_display.hpp
 * @brief Klasa bazowa do obsługi 4-cyfrowego wyświetlacza 7-segmentowego.
 *
 * W prostych słowach:
 * To „ekranik” w naszym samochodzie złożony z 4 cyfr świecących segmentów (takich jak
 * w starym budziku). Klasa tłumaczy liczby całkowite, ułamkowe oraz krótkie napisy
 * na kody zrozumiałe dla konkretnego sterownika wyświetlacza, dzięki czemu podczas
 * testów przy torze możemy odczytać np. prędkość albo napięcie baterii bez komputera.
 *
 * @note W przeciwieństwie do większości innych plików HALiny, klasa `HALina_Display`
 *       nie znajduje się w przestrzeni nazw `halina`.
 * @note Nagłówek `<gsl/gsl>` nie jest tu bezpośrednio wykorzystywany.
 */
#pragma once

#include <gsl/gsl>
#include <array>
#include <cstdint>
#include <cstring>

/**
 * @class HALina_Display
 * @brief Abstrakcyjna klasa bazowa przechowująca bufor 4 znaków i kropek dziesiętnych.
 *
 * Klasa koduje znaki do wewnętrznego bufora `displayBuffer`:
 * - `0..9` — cyfry `'0'..'9'`
 * - `10` (`SPECIAL_CHARACTERS::DASH`) — minus / kreska `'-'`
 * - `11` (`SPECIAL_CHARACTERS::SPACE`) — spacja (puste miejsce)
 * - `12..39` — znaki ASCII z przedziału `'A'..'\\'` (wielkie litery oraz `[` i `\`)
 *
 * W prostych słowach:
 * Przygotowuje w pamięci dokładnie to, co ma się zaświecić na 4 cyfrach (jaki znak
 * i czy pali się kropka), a samo fizyczne sterowanie diodami zostawia klasie pochodnej
 * w metodzie `update()`.
 *
 * @warning Klasa nie posiada wirtualnego destruktora — nie należy usuwać obiektów
 *          klas pochodnych przez wskaźnik na `HALina_Display`.
 */
class HALina_Display {
protected:
    /// Bufor kodów znaków dla 4 pozycji wyświetlacza (indeks 0 to najbardziej lewa cyfra).
    uint8_t displayBuffer[4] = {0, 0, 0, 0};
    /// Flagi kropek dziesiętnych odpowiadające kolejnym pozycjom wyświetlacza.
    std::array<bool, 4> dot = {false};

public:
    /**
     * @brief Odświeża fizyczny wyświetlacz na podstawie zawartości `displayBuffer` i `dot`.
     *
     * W prostych słowach:
     * Przepisuje przygotowaną treść z pamięci na prawdziwe diody LED wyświetlacza.
     * Zwykle wywołuje się ją cyklicznie (np. z timera, bo wyświetlacze są multipleksowane).
     */
    virtual void update() = 0;

    /**
     * @brief Inicjalizuje sprzęt odpowiedzialny za sterowanie wyświetlaczem.
     *
     * W prostych słowach:
     * Konfiguruje piny lub magistralę wyświetlacza na starcie programu.
     */
    virtual void init() = 0;

    /**
     * @enum SPECIAL_CHARACTERS
     * @brief Kody znaków specjalnych używane w `displayBuffer` obok cyfr `0..9`.
     *
     * W prostych słowach:
     * Liczby 0–9 oznaczają zwykłe cyfry, więc na minus i puste pole potrzebujemy
     * dodatkowych kodów: 10 i 11.
     */
    enum class SPECIAL_CHARACTERS : uint8_t {
        DASH = 10,  ///< Kreska / znak minusa (`'-'`).
        SPACE = 11  ///< Puste pole (wyłączone segmenty).
    };

    /**
     * @brief Wpisuje do bufora 4-znakowy tekst (cyfry, `'-'` oraz znaki ASCII `'A'..'\\'`).
     * @param data Wskaźnik na tablicę znaków o długości co najmniej 4 bajtów.
     *
     * W prostych słowach:
     * Pozwala pokazać na wyświetlaczu krótki napis, np. `"STOP"` albo `"GO  "`.
     * Małe litery i nieznane symbole są zamieniane na puste miejsce (spację).
     *
     * @warning Pętla zawsze odczytuje dokładnie 4 bajty (`i = 0..3`), nie zatrzymując
     *          się na znaku końca napisu `'\0'`. Przekazanie krótszego napisu spowoduje
     *          odczyt poza końcem łańcucha!
     * @warning Zakres `'A'..'\\'` (ASCII 65–92) obejmuje wielkie litery `'A'..'Z'` oraz
     *          dodatkowo znaki `'['` i `'\\'`, ale nie obsługuje małych liter `'a'..'z'`.
     */
    void print(const char* data) {
        memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE), 4);
        dot = {false};
        for(auto i = 0; i < 4; i++) {
            uint8_t digit = data[i];
            if (digit >= '0' && digit <= '9') {
                // Kod ASCII '0' to 48 -> mapowanie '0'..'9' na wartości 0..9.
                displayBuffer[i] = digit - 48;
            } else if (digit == '-') {
                displayBuffer[i] = static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH);
            } else if (digit >= 'A' && digit <= '\\') {
                // Kody 0..9 to cyfry, 10 to DASH, 11 to SPACE -> litery startują od 12.
                displayBuffer[i] = (digit - 'A') + 12;
            } else {
                displayBuffer[i] = static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE);
            }
        }
    }

    /**
     * @brief Zwraca wskaźnik na pierwszy element wewnętrznego bufora znaków.
     * @return Wskaźnik na 4-elementową tablicę `displayBuffer`.
     *
     * W prostych słowach:
     * Daje bezpośredni dostęp do tablicy kodów znaków (np. dla testów lub własnego sterownika).
     */
    uint8_t* getBuffer() {
        return &displayBuffer[0];
    }

    /**
     * @brief Wpisuje do bufora liczbę całkowitą bez znaku z zakresu `0..9999`.
     * @param data Liczba do wyświetlenia. Gdy `data >= 10000`, wyświetlacz pokaże `"----"`.
     *
     * W prostych słowach:
     * Rozbija liczbę na cztery pojedyncze cyfry (tysiące, setki, dziesiątki, jedności),
     * żeby pokazać ją na ekranie. Jeśli liczba się nie mieści, wyświetla cztery kreski.
     *
     * @note Wiodące zera nie są wygaszane (np. `5` zostanie zapisane jako `0005`).
     */
    void print(uint32_t data) {
        memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE), 4);
        dot = {false};
        if(data < 10000) {
            // Rozbicie liczby na cyfry dziesiętne od najbardziej znaczącej.
            displayBuffer[0] = (data / 1000);
            data -= ((data / 1000) * 1000);
            displayBuffer[1] = (data / 100);
            data -= ((data / 100) * 100);
            displayBuffer[2] = data / 10;
            data -= ((data / 10) * 10);
            displayBuffer[3] = data;
        } else {
            // Przepełnienie zakresu wyświetlacza sygnalizowane czterema kreskami.
            memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH), 4);
        }
    }

    /**
     * @brief Wpisuje do bufora liczbę całkowitą ze znakiem z zakresu `-999..9999`.
     * @param data Liczba do wyświetlenia. Poza zakresem wyświetlacz pokaże `"----"`.
     *
     * W prostych słowach:
     * Podobnie jak wersja bez znaku, ale obsługuje też liczby ujemne — wtedy na
     * pierwszym miejscu z lewej pojawia się minus, a na trzech pozostałych cyfry.
     *
     * @note Wiodące zera nie są wygaszane (np. `-5` zostanie zapisane jako `-005`,
     *       a `5` jako `0005`).
     */
    void print(int data) {
        memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE), 4);
        dot = {false};
        if (data < -999 || data > 9999) {
            memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH), 4);
            return;
        }

        if (data < 0) {
            // Dla liczb ujemnych pierwsze pole zajmuje znak minusa.
            displayBuffer[0] = static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH);
            data = -data;
        } else {
            displayBuffer[0] = (data / 1000) ;
            data -= ((data / 1000) * 1000);
        }

        displayBuffer[1] = (data / 100);
        data -= ((data / 100) * 100);
        displayBuffer[2] = data / 10;
        data -= ((data / 10) * 10);
        displayBuffer[3] = data;
    }


    /**
     * @brief Wpisuje do bufora liczbę zmiennoprzecinkową z 1 lub 2 miejscami po przecinku.
     * @param data Liczba do wyświetlenia (zakres: `[-99.9, 99.9]` dla `precision == 1`
     *             lub `[-9.99, 9.99]` dla `precision == 2`).
     * @param precision Liczba cyfr po przecinku — obsługiwane są wyłącznie wartości `1` lub `2`.
     *
     * W prostych słowach:
     * Przydaje się do pokazywania ułamków, np. napięcia baterii `7.42` V albo wzmocnienia
     * regulatora PID `12.5`. Pierwsze pole jest zarezerwowane na ewentualny minus,
     * a kropka zapala się na odpowiedniej pozycji.
     *
     * @warning Dla wartości `precision` innych niż `1` lub `2` zmienna `uintData` pozostaje
     *          równa `0` i wyświetlane jest ` 000` lub `-000` bez kropki dziesiętnej.
     * @warning Konwersja `static_cast<uint32_t>(data * 10.0f / 100.0f)` ucina część
     *          ułamkową zamiast zaokrąglać (z powodu niedokładności `float` np. `1.20`
     *          może zostać wyświetlone jako `1.19`).
     */
    void print(float data, uint8_t precision) {
        dot = {false};
        memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE), 4);
        uint32_t uintData = 0;

        if (data < 0.0f) {
            displayBuffer[0] = static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH);
            data = -data;
        } else {
            displayBuffer[0] = static_cast<uint8_t >(SPECIAL_CHARACTERS::SPACE);
        }

        if (precision == 1) {
            if (data > 99.9f) {
                memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH), 4);
                return;
            }
            // Przesunięcie przecinka o 1 miejsce -> format "_XX.X".
            uintData = static_cast<uint32_t >(data * 10.0f);
            dot[2] = true;
        } else if (precision == 2) {
            if (data > 9.99f) {
                memset(displayBuffer, static_cast<uint8_t >(SPECIAL_CHARACTERS::DASH), 4);
                return;
            }

            // Przesunięcie przecinka o 2 miejsca -> format "_X.XX".
            uintData = static_cast<uint32_t >(data * 100.0f);
            dot[1] = true;
        }
        displayBuffer[1] = (uintData / 100);
        uintData -= ((uintData / 100) * 100);
        displayBuffer[2] = uintData / 10;
        uintData -= ((uintData / 10) * 10);
        displayBuffer[3] = uintData;
    }
};

