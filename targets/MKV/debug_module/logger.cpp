//
// Created by kamil on 04.01.2020.
//

/**
 * @file logger.cpp
 * @brief Implementacja funkcji wykonawczych systemu logowania (`log_write` oraz konfiguracja callbacków).
 *
 * Formatuje linie logów w postaci:
 * `<czas> | <nazwa_pliku>: <linia> | <KANAŁ>(<POZIOM>): <treść>\n\r`
 * i wysyła je znak po znaku za pomocą zarejestrowanej funkcji `write` (przy użyciu
 * lekkiej biblioteki `printf.h` z funkcjami `fctprintf`/`vfctprintf`).
 *
 * W prostych słowach:
 * To tutaj komunikaty z makr `log_info(...)` itd. zamieniają się w czytelny tekst
 * ze znacznikiem czasu, nazwą pliku i numerem linii, a następnie lecą przez podpięty
 * kanał wyjściowy (zwykle UART).
 */

#include <filesystem>

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace fs = std::filesystem;

#include "logger.h"

#include "printf.h"

/// Trzyliterowe skróty poziomów ważności logów indeksowane wartościami 0..7 (`LOG_LEVEL_*`).
static const char* const abbreviations[] = {"EMG", "ALT", "CRT ", "ERR", "WRN", "NOT", "INF", "DBG"};

static log_timeWrapper  timestamp = NULL; ///< Zarejestrowana funkcja zwracająca czas systemowy.
static log_writeWrapper write     = NULL; ///< Zarejestrowana funkcja wysyłająca pojedynczy znak.

// -----------------------------------------------------------------------------
//  HAL_LOG_Log
// -----------------------------------------------------------------------------
/**
 * @brief Formatuje i wypisuje pojedynczy wpis logu przez funkcję `write`.
 *
 * @param channel     Numer kanału (nieużywany w czasie wykonania — walidacja odbywa się w preprocesorze).
 * @param level       Poziom logu `0..7` (indeks tablicy `abbreviations`).
 * @param channelName Tekstowa nazwa kanału (lub `KANAŁ_PODKANAŁ`).
 * @param filename    Ścieżka do pliku źródłowego (`__FILENAME__`).
 * @param line        Numer linii w pliku źródłowym (`__LINE__`).
 * @param format      Łańcuch formatujący w stylu `printf`.
 * @param ...         Dodatkowe argumenty formatowania.
 *
 * @note Funkcja szuka separatora Windows `\\` w `filename`. Jeśli go nie znajdzie,
 *       `shift` przyjmuje `std::string::npos`, a `filename + shift + 1` daje `filename + 0`
 *       dzięki zawinięciu arytmetyki bez znaku `size_t`.
 * @note Jeśli `write == NULL`, wywołanie jest bezpiecznie ignorowane.
 *
 * W prostych słowach:
 * Składa ładny nagłówek z aktualnym czasem, nazwą pliku, numerem linii, kanałem i poziomem,
 * dokleja właściwy tekst komunikatu i dopisuje znak nowej linii.
 */
void log_write(const uint8_t channel, const uint8_t level, const char* const channelName, const char* const filename, const int line, const char* format, ...) {
    (void)channel;
    if (write) {
        std::string str   = filename;
        size_t      shift = str.find_last_of("\\"); // Wyodrębnienie samej nazwy pliku dla ścieżek Windows.
        // Checking if channel number is in bounds was done in preprocessing stage
        uint32_t currentTime = 0;
        if (timestamp) {
            currentTime = timestamp();
        }
        // Wypisanie nagłówka logu przy użyciu lekkiego fctprintf.
        fctprintf(write, NULL, "%" PRIu32 " | %s: %4d | %s(%s): ", currentTime, filename + shift + 1, line, channelName, abbreviations[level]);
        // Write the very log message — właściwa treść komunikatu użytkownika.
        va_list args;
        va_start(args, format);
        vfctprintf(write, NULL, format, args);
        va_end(args);
        fctprintf(write, NULL, "\n\r");
    }
} /* HAL_LOG_Log */

/**
 * @brief Rejestruje funkcję dostarczającą znacznik czasu dla wpisów logów.
 *
 * @param timestampFunction Wskaźnik na funkcję zwracającą czas (`uint32_t`).
 *
 * @warning Przekazanie `NULL` celowo zatrzymuje program w nieskończonej pętli `while (1)`
 *          (sygnalizacja błędu konfiguracji w środowisku embedded).
 *
 * W prostych słowach:
 * Podpina zegarek do loggera. Jeśli ktoś przez pomyłkę poda pusty wskaźnik (`NULL`),
 * program zatrzyma się w miejscu, żeby łatwo było wykryć błąd podczas uruchamiania.
 */
void log_setTimesourceFunction(log_timeWrapper timestampFunction) {
    if (!timestampFunction) {
        while (1) {
            ;
        }
    }
    timestamp = timestampFunction;
}

/**
 * @brief Rejestruje funkcję odpowiedzialną za wypisanie pojedynczego znaku logu.
 *
 * @param writeFunction Wskaźnik na funkcję wyjściową (np. wrapper wysyłający znak po UART).
 *
 * @warning Przekazanie `NULL` celowo zatrzymuje program w nieskończonej pętli `while (1)`.
 *
 * W prostych słowach:
 * Podpina „wyjście” loggera (np. port szeregowy do komputera). Podanie `NULL`
 * zatrzymuje wykonanie programu w nieskończonej pętli.
 */
void log_setWriteFunction(log_writeWrapper writeFunction) {
    if (!writeFunction) {
        while (1) {
            ;
        }
    }
    write = writeFunction;
}

