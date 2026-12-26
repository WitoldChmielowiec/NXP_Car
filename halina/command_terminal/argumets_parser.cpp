/**
 * @file argumets_parser.cpp
 * @brief Jawne specjalizacje szablonu `parser::parse<T>` dla typów `double`, `int` i `float`.
 *
 * W prostych słowach:
 * To mały „tłumacz” używany przez terminal komend (`Command.h`), który zamienia fragment
 * tekstu przysłany z komputera na konkretną liczbę — całkowitą albo zmiennoprzecinkową.
 *
 * @note Nazwa pliku zawiera literówkę (`argumets_parser.cpp` zamiast `arguments_parser.cpp`).
 * @warning Funkcje `atof` i `atoi` wymagają ciągu zakończonego znakiem `'\0'`, czego
 *          `std::string_view::data()` w ogólnym przypadku nie gwarantuje. Ponadto przy
 *          błędzie konwersji po cichu zwracają `0` bez sygnalizacji błędu.
 */
#include "Command.h"

namespace parser {

    /**
     * @brief Parsuje początek widoku tekstu `s` jako liczbę podwójnej precyzji `double`.
     * @param s Widok tekstu zawierający liczbę (musi być zakończony `'\0'`).
     * @return Wartość `double` odczytana przez `atof` (lub `0.0` przy błędzie).
     *
     * W prostych słowach:
     * Zamienia tekst typu `"3.1415"` na liczbę `double`.
     */
    template<> double parse<double>(std::string_view const s) {
        return atof(s.data());
    }

    /**
     * @brief Parsuje początek widoku tekstu `s` jako liczbę całkowitą `int`.
     * @param s Widok tekstu zawierający liczbę (musi być zakończony `'\0'`).
     * @return Wartość `int` odczytana przez `atoi` (lub `0` przy błędzie).
     *
     * W prostych słowach:
     * Zamienia tekst typu `"42"` albo `"-10"` na liczbę całkowitą `int`.
     */
    template<> int parse<int>(std::string_view const s) {
        return atoi(s.data());
    }

    /**
     * @brief Parsuje początek widoku tekstu `s` jako liczbę zmiennoprzecinkową `float`.
     * @param s Widok tekstu zawierający liczbę (musi być zakończony `'\0'`).
     * @return Wartość `float` odczytana przez `atof` i skonwertowana do `float` (lub `0.0f`).
     *
     * W prostych słowach:
     * Zamienia tekst typu `"1.25"` na liczbę `float` (np. współczynnik PID).
     */
    template<> float parse<float>(std::string_view const s) {
        return atof(s.data());
    }
}