/**
 * @file Command.h
 * @brief Definicja pojedynczej komendy terminala tekstowego oraz szablonów parsera argumentów.
 *
 * W prostych słowach:
 * Podczas strojenia samochodu przez UART możemy wysyłać komendy typu `pid 1.2 0.05 0.1`
 * albo `speed 0.6`. Klasa `Command` kojarzy nazwę komendy z funkcją (callbackiem),
 * a przestrzeń nazw `parser` pomaga wyłuskać liczby (np. `float` lub `int`) z tekstu
 * następującego po nazwie.
 *
 * @note Makro strażnika nagłówka `ZUMO_COMMAND_H` pochodzi ze starszego projektu robota Zumo.
 * @note Plik używa `std::is_same` bez bezpośredniego `#include <type_traits>` (polega
 *       na pośrednim dołączeniu przez inne nagłówki standardowe).
 */
#ifndef ZUMO_COMMAND_H
#define ZUMO_COMMAND_H

#include <functional>
#include <utility>
#include <tuple>
#include <array>
#include <cstring>
#include <string_view>
#include <cstdint>
#include <cstdlib>

/**
 * @class Command
 * @brief Reprezentuje jedną zarejestrowaną komendę terminala (nazwę, opis i callback).
 *
 * W prostych słowach:
 * To pojedynczy wpis w „książce komend” naszego samochodu: pamięta nazwę polecenia
 * (np. `"pid"`), jego opis i funkcję, którą trzeba uruchomić, gdy użytkownik wpisze
 * taką nazwę w terminalu.
 *
 * @note Pole `description` jest przechowywane, ale obecnie nie posiada gettera ani nie
 *       jest nigdzie używane (np. do wypisania pomocy `help`).
 */
class Command {
    const char* name;        ///< Nazwa komendy (wskaźnik na tekst zakończony `'\0'`).
    size_t  name_len = 0;    ///< Zapamiętana długość nazwy komendy w znakach.
    const char* description; ///< Tekstowy opis komendy (obecnie nieużywany).
public:
    /// Funkcja wywoływana po dopasowaniu komendy; otrzymuje wskaźnik na tekst argumentów.
    std::function<void(const char*)> callback_handler;

public:
    /**
     * @brief Tworzy obiekt komendy z nazwą, opisem oraz funkcją obsługującą.
     * @param name Nazwa komendy (C-string zakończony `'\0'`).
     * @param description Krótki opis przeznaczenia komendy.
     * @param callback_handler Funkcja wywoływana po rozpoznaniu komendy, przyjmująca
     *                         ciąg znaków z argumentami.
     *
     * W prostych słowach:
     * Rejestruje nową komendę: „gdy przyjdzie tekst `name`, uruchom `callback_handler`”.
     */
    Command(const char* name, const char* description ,std::function<void(const char*)> callback_handler ) : name(name), name_len(strlen(name)), description(description), callback_handler(std::move(callback_handler)) {

    }

    /**
     * @brief Sprawdza, czy podany prefiks tekstu pasuje do nazwy komendy i wywołuje callback.
     * @param data Bufor z odebraną linią (pierwsza spacja lub koniec linii powinna być już
     *             zamieniona na `'\0'`).
     * @param data_len Długość nazwy komendy wyodrębnionej z `data`.
     * @return `true`, jeśli komenda pasowała i wywołano `callback_handler`; w przeciwnym razie `false`.
     *
     * W prostych słowach:
     * Porównuje wpisaną nazwę komendy ze swoją nazwą. Jeśli pasuje, przeskakuje znak
     * `'\0'` wstawiony przez `CommandManager` i przekazuje resztę linii (argumenty)
     * do funkcji obsługującej.
     *
     * @warning **Potencjalny odczyt poza buforem / śmieciowe dane:** Jeśli użytkownik wysłał
     *          samą komendę bez argumentów, `data + name_len + 1` wskazuje jeden bajt ZA
     *          znakiem `'\0'` końca linii (np. na stare dane z poprzedniej komendy w statycznym
     *          buforze `cmd_buffer`!).
     */
    bool parse(char * data, size_t data_len) {
        if (data_len != name_len) {
            return false;
        }

        if (memcmp(data, name, name_len) == 0) {
            // +1 przeskakuje znak '\0' postawiony w miejscu pierwszej spacji po nazwie komendy.
            callback_handler((char *)data + name_len + 1);
            return true;
        }
        return false;
    }
};

/**
 * @namespace parser
 * @brief Zestaw szablonowych funkcji pomocniczych do zamiany argumentów tekstowych na liczby.
 *
 * W prostych słowach:
 * Gdy terminal dostaje napis `"1.5 2.0 3"`, funkcje z `parser` zamieniają ten tekst
 * na prawdziwe liczby w C++ (`float`, `int`, `double`, `uint32_t`), żeby można je było
 * od razu wpisać np. do regulatora PID.
 */
namespace parser {
    /**
     * @brief Deklaracja szablonu parsującego pojedynczą wartość typu `T` z widoku tekstu.
     * @tparam T Docelowy typ wartości (specjalizacje dla `double`, `int`, `float` znajdują się
     *           w pliku `argumets_parser.cpp`).
     * @param s Tekst wejściowy zawierający wartość do sparsowania.
     * @return Sparsowana wartość typu `T`.
     *
     * W prostych słowach:
     * Zamienia początek podanego napisu na jedną liczbę wybranego typu.
     */
    template<class T> T parse(std::string_view const s);

    /**
     * @brief Rekurencyjnie parsuje krotkę różnotypowych wartości oddzielonych spacją.
     * @tparam T0 Typ pierwszego argumentu do odczytania.
     * @tparam T Typy kolejnych argumentów.
     * @param s Tekst zawierający argumenty rozdzielone pojedynczą spacją.
     * @return `std::tuple<T0, T...>` ze sparsowanymi wartościami.
     *
     * W prostych słowach:
     * Pozwala jedną linijką wczytać kilka różnych typów naraz, np.
     * `auto [kp, ki, n] = parser::get<float, float, int>(args);`.
     *
     * @warning Jeśli w `s` brakuje spacji (`spacePos == std::string_view::npos`), a zostały
     *          jeszcze kolejne typy `T...` do odczytania, wyrażenie `spacePos + 1` przepełnia
     *          się do `0` i rekurencja po cichu ponownie parsuje ten sam początek napisu!
     * @warning Specjalizacje `parse<T>` używają `atof`/`atoi` na `s.data()`, więc zakładają,
     *          że widok `string_view` jest zakończony znakiem `'\0'`.
     */
    template<class T0, class... T>  std::tuple<T0, T...>  get(std::string_view const s) {
        const auto spacePos = s.find_first_of(' ', 0);

        auto val =  parse<T0>(s);

        // Wariant kompilacyjny: jeśli zostały kolejne typy w paczce `T...`, parsujemy resztę tekstu po spacji.
        if constexpr (sizeof ...(T)) {
            return std::tuple_cat(std::make_tuple(val), get<T...>(s.substr(spacePos+ 1)));
        } else {
            return std::make_tuple(val);
        }
    }

    /**
     * @brief Parsuje stałą liczbę (`size`) argumentów tego samego typu `T` z C-stringa.
     * @tparam T Typ elementów tablicy — obsługiwane są `float`, `int` oraz `uint32_t`.
     * @tparam size Liczba wartości do odczytania z napisu.
     * @param data Tekst zakończony `'\0'` zawierający liczby rozdzielone białymi znakami.
     * @return `std::array<T, size>` z odczytanymi wartościami (dla nieobsługiwanego typu: same zera).
     *
     * W prostych słowach:
     * Wygodne, gdy chcemy wczytać np. trzy współczynniki PID jako tablicę trzech `float`-ów:
     * `auto vals = parser::get<float, 3>(args);`.
     *
     * @warning Brak sprawdzania błędów parsowania (gdy `end == data`, brakująca liczba
     *          zostanie po cichu zamieniona na `0`).
     * @warning Dla `uint32_t` używana jest funkcja `strtol` (ze znakiem), co może zniekształcić
     *          duże liczby dodatnie lub ujemne wartości wejściowe.
     * @note Dla `float` używane jest `strtod` z niejawną konwersją z `double` do `float`.
     */
    template<typename T, int size>
    std::array<T, size> get (const char * data) {
        std::array<T, size> return_data {};

        if constexpr (std::is_same<T, float>() ) {
            char *end;

            for (int i=0; i < size; i++) {
                // `strtod` zapisuje w `end` pozycję zaraz za odczytaną liczbą dla kolejnej iteracji.
                return_data[i] = strtod(data, &end);
                data = end;
            }
        } else if constexpr (std::is_same<int, T>() || std::is_same<uint32_t, T>()) {
            char *end;

            for (int i=0; i < size; i++) {
                // Podstawa 10 oznacza parsowanie liczby w systemie dziesiętnym.
                return_data[i] = strtol(data, &end, 10);
                data = end;
            }
        }
        return return_data;
    }
}





#endif //ZUMO_COMMAND_H
