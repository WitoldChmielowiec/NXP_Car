/**
 * @file command_manager.h
 * @brief Menedżer terminala tekstowego z buforami cyklicznymi RX/TX i obsługą listy komend.
 *
 * W prostych słowach:
 * To „konsola debugowa” naszego samochodu NXP Cup działająca np. przez UART albo Bluetooth.
 * Zbiera litery wpisywane na komputerze (nawet w przerwaniu), składa z nich całe polecenia
 * po pojawieniu się znaku końca linii (`end_char`), uruchamia pasującą komendę z listy
 * i odsyła odpowiedzi tekstowe z powrotem do komputera.
 *
 * @note Plik korzysta z `sprintf` oraz `std::array`/`uint8_t`, nie dołączając bezpośrednio
 *       `<cstdio>`, `<array>` ani `<cstdint>` (polega na pośrednim dołączeniu).
 */
#pragma once

#include "cyclicBuffer.hpp"
#include <functional>
#include <utility>
#include "Command.h"

/**
 * @class CommandManager
 * @brief Szablonowy menedżer kolejki komend tekstowych i buforowanego wypisywania odpowiedzi.
 * @tparam size Liczba zarejestrowanych komend w tablicy `commands`.
 * @tparam end_char Znak oznaczający koniec komendy (np. `'\n'` lub `'\r'`).
 * @tparam echo Jeśli `true`, każdy odebrany znak jest automatycznie odsyłany z powrotem (echo).
 *
 * W prostych słowach:
 * Działa jak prosty terminal w samochodzie: oddziela szybkie przerwanie odbierające znaki
 * (`put_char`) od spokojniejszej pętli głównej (`run`), która parsuje pełne komendy
 * i wysyła odpowiedzi po jednym znaku na cykl.
 */
template <int size, char end_char, bool echo>
class CommandManager {
    /// Pomocniczy bufor do formatowania liczb funkcją `sprintf`.
    /// @warning Rozmiar 10 bajtów jest za mały dla `uint32_t` max (`4294967295` + `'\0'` = 11 bajtów)
    ///          oraz większych liczb `float` w formacie `%.2f` — ryzyko przepełnienia bufora!
    char buff[10] = {0};
    /// Pojemność buforów cyklicznych nadawczego i odbiorczego (w bajtach).
    constexpr static size_t buff_size = 50;
    /// Bufor cykliczny znaków odebranych (RX).
    CyclicBuffer_data<char, buff_size> buffer_rx;
    /// Bufor cykliczny znaków do wysłania (TX).
    CyclicBuffer_data<char, buff_size> buffer_tx;
    /// Licznik kompletnych komend oczekujących w `buffer_rx`.
    /// @warning Brak `volatile`, mimo że zmienna jest współdzielona między przerwaniem a pętlą główną.
    uint8_t commands_in_buffer = 0;

    void (*enable_interrupts)() = nullptr;  ///< Callback włączający przerwania (wyjście z sekcji krytycznej).
    void (*disable_interrupts)() = nullptr; ///< Callback wyłączający przerwania (wejście do sekcji krytycznej).
    std::array<Command, size> commands;     ///< Tablica wszystkich zarejestrowanych komend.
    void (*print_handler)(char) = nullptr;  ///< Callback wysyłający pojedynczy znak na zewnątrz (np. przez UART).

    /// Długość nazwy aktualnie przetwarzanej komendy (wykryta do pierwszej spacji lub `'\0'`).
    uint8_t command_title_len = 0;
public:
    /**
     * @brief Konstruuje menedżer komend z funkcjami sekcji krytycznej oraz tablicą komend.
     * @param enable_interrupts Funkcja przywracająca przerwania po zakończeniu dostępu do bufora RX.
     * @param disable_interrupts Funkcja blokująca przerwania na czas operacji na buforze RX.
     * @param commands Stała tablica zarejestrowanych obiektów `Command`.
     *
     * W prostych słowach:
     * Tworzy terminal i mówi mu, jak chwilowo zatrzymać przerwania, żeby przerwanie UART
     * i pętla główna nie „pokłóciły się” o ten sam bufor.
     */
    explicit CommandManager(void (*enable_interrupts)(), void (*disable_interrupts)(),  std::array<Command, size> commands) :
        enable_interrupts(enable_interrupts), disable_interrupts(disable_interrupts), commands(commands), print_handler(nullptr) {
    }

    /**
     * @brief Włącza menedżer komend, rejestrując funkcję wysyłającą pojedynczy znak.
     * @param print_handler_ Wskaźnik na funkcję nadawczą (np. wysyłającą znak przez UART).
     * @return `true`, jeśli menedżer był wcześniej wyłączony i został uruchomiony; `false`, jeśli był już aktywny.
     *
     * W prostych słowach:
     * Podłącza „głośnik” terminala — od tego momentu `run()` będzie wiedział, gdzie wysyłać znaki.
     */
    bool init(void (*print_handler_)(char)) {
        if (print_handler == nullptr) {
            print_handler = print_handler_;
            return true;
        }
        return false;
    }

    /**
     * @brief Wyłącza menedżer komend, zerując wskaźnik `print_handler`.
     *
     * W prostych słowach:
     * Odłącza terminal — `run()` przestaje wysyłać dane i przetwarzać komendy.
     */
    void deinit()  {
        print_handler = nullptr;
    }

    /**
     * @brief Dodaje napis (C-string) do bufora nadawczego TX.
     * @param s Wskaźnik na tekst zakończony znakiem `'\0'`.
     * @return Liczba znaków przekazanych do bufora (niezależnie od tego, czy wszystkie się zmieściły).
     *
     * W prostych słowach:
     * Pozwala wypisać komunikat na komputer, np. `terminal.print("OK\n")`.
     *
     * @note Jeśli napis jest dłuższy niż wolne miejsce w `buffer_tx` (pojemność 50 bajtów),
     *       nadmiarowe znaki zostaną po cichu utracone.
     */
    size_t print(const char *s) {
        size_t size_d = 0;
        char c;
        while ((c = *s) != '\0') {
            print(c);
            s++;
            size_d++;
        }
        return size_d;
    }

    /**
     * @brief Formatuje liczbę `uint16_t` jako tekst dziesiętny i dopisuje do bufora TX.
     * @param value Wartość do wypisania.
     *
     * W prostych słowach:
     * Zamienia krótką liczbę całkowitą na napis i wrzuca go do kolejki wysyłania.
     * @note Używa formatu `"%d"` zamiast `"%u"` (działa poprawnie na 32-bitowym `int` przez promocję).
     */
    void print(uint16_t value) {
        sprintf(buff, "%d", value);
        print(buff);
    }

    /**
     * @brief Formatuje liczbę `uint32_t` jako tekst dziesiętny i dopisuje do bufora TX.
     * @param value Wartość do wypisania.
     *
     * W prostych słowach:
     * Wypisuje dużą liczbę całkowitą bez znaku do terminala.
     * @warning Dla wartości `>= 1000000000` (10 cyfr + `'\0'` = 11 bajtów) `sprintf`
     *          przepełni 10-bajtowy bufor `buff`!
     */
    void print(uint32_t value) {
        sprintf(buff, "%lu", value);
        print(buff);
    }

    /**
     * @brief Formatuje liczbę `int16_t` jako tekst dziesiętny i dopisuje do bufora TX.
     * @param value Wartość do wypisania.
     *
     * W prostych słowach:
     * Wypisuje liczbę całkowitą ze znakiem (np. ujemną) do terminala.
     */
    void print(int16_t value) {
        sprintf(buff, "%d", value);
        print(buff);
    }

    /**
     * @brief Formatuje liczbę `float` z 2 miejscami po przecinku i dopisuje do bufora TX.
     * @param value Wartość do wypisania.
     *
     * W prostych słowach:
     * Wypisuje ułamek (np. nastawę PID albo napięcie baterii) z dokładnością do 0.01.
     * @warning Dla dużych wartości (np. `>= 1000000.0f` lub `<= -100000.0f`) wynikowy napis
     *          przekroczy 10 bajtów i przepełni bufor `buff`!
     */
    void print(float value) {
        sprintf(buff, "%.2f", value);
        print(buff);
    }

    /**
     * @brief Dodaje pojedynczy znak do bufora nadawczego TX.
     * @param c Znak do wysłania.
     *
     * W prostych słowach:
     * Wkłada jedną literę do „skrzynki nadawczej”, skąd `run()` wyśle ją na zewnątrz.
     */
    void print(char c) {
        buffer_tx.append(c);
    }

    /**
     * @brief Sprawdza, czy terminal jest zainicjalizowany i gotowy do pracy.
     * @return `true`, jeśli zarejestrowano `print_handler`.
     *
     * W prostych słowach:
     * Mówi, czy wcześniej wywołano `init()`.
     */
    bool is_enabled() {
        return (print_handler != nullptr);
    }

    /**
     * @brief Przyjmuje pojedynczy znak odebrany np. w przerwaniu UART i zapisuje go w `buffer_rx`.
     * @param c Odebrany znak.
     * @return `true`, jeśli `print_handler` jest ustawiony; w przeciwnym razie `false`.
     *
     * W prostych słowach:
     * Funkcja, którą woła sterownik UART za każdym razem, gdy z komputera przyjdzie nowy znak.
     * Jeśli włączono `echo`, znak od razu trafia do odesłania, a gdy przyjdzie znak końca
     * linii (`end_char`), licznik gotowych komend rośnie o 1.
     *
     * @warning Nawet jeśli `buffer_rx.append(c)` zwróci `false` (bufor pełny), przy znaku
     *          `end_char` licznik `commands_in_buffer` zostanie zwiększony!
     */
    bool put_char(char c) {
        if constexpr (echo) {
            print(c);
        }

        buffer_rx.append(c);
        if (c == end_char) {
            commands_in_buffer++;
        }

        if (print_handler) {
            return true;
        }
        return false;
    }

    /**
     * @brief Cykliczna obsługa terminala: wysyła 1 bajt z TX i przetwarza gotowe komendy z RX.
     *
     * W prostych słowach:
     * „Serce” terminala wywoływane w głównej pętli programu. Wysyła jeden znak z kolejki
     * nadawczej, bezpiecznie (z wyłączonymi przerwaniami) pobiera liczbę czekających komend,
     * a potem każdą z nich kopiuje i przekazuje do rozpoznania.
     *
     * @note W każdym wywołaniu `run()` wysyłany jest maksymalnie JEDEN znak z `buffer_tx`,
     *       więc funkcję należy wywoływać odpowiednio często.
     */
    void run() {
        if (!is_enabled()) {
            return;
        }

        if (!buffer_tx.isEmpty()) {
            if (print_handler) {
                print_handler(buffer_tx.get());
            }
        }

        // Sekcja krytyczna: atomowe odczytanie i wyzerowanie licznika współdzielonego z przerwaniem.
        disable_interrupts();
        uint8_t commands_in_fifo_local = commands_in_buffer;
        commands_in_buffer = 0;
        enable_interrupts();

        while (commands_in_fifo_local--) {
            command_title_len = 0;
            char* cmd_buffer = copy_from_fifo_to_buffer();
            parse(cmd_buffer);
        }
    }

    /**
     * @brief Wyodrębnia nazwę komendy z linii tekstu i uruchamia pierwszą pasującą komendę.
     * @param data Bufor z linią komendy zakończoną `'\0'`.
     *
     * W prostych słowach:
     * Szuka pierwszej spacji (albo końca tekstu), wstawia tam `'\0'`, żeby oddzielić nazwę
     * komendy od argumentów, a potem sprawdza po kolei wszystkie komendy z listy `commands`.
     *
     * @warning Pętla przeszukuje maksymalnie 20 pierwszych znaków nazwy komendy.
     * @note Pętla `for (auto command : commands)` kopiuje każdy obiekt `Command` przez wartość
     *       (zamiast referencji `auto&`).
     */
    void parse(char* data) {
        for (uint8_t i = 0; i < 20; i ++) {
            if (data[i] == ' ' || data[i] == '\0') {
                // Rozdzielenie nazwy komendy od części argumentowej znakiem końca ciągu.
                data[i] = '\0';
                command_title_len = i;
                break;
            }
        }
        for (auto command : commands) {
            if (command.parse(data, command_title_len)) {
                return;
            }
        }
    }

    /**
     * @brief Kopiuje pojedynczą linię komendy z bufora cyklicznego `buffer_rx` do statycznego bufora.
     * @return Wskaźnik na wewnętrzny statyczny bufor `cmd_buffer` (100 bajtów).
     *
     * W prostych słowach:
     * Wyciąga znaki z kolejki odbiorczej aż do znaku końca linii (`end_char`) i zamienia go
     * na `'\0'`, tworząc zwykły napis C gotowy do parsowania.
     *
     * @warning **ZNANY BŁĄD W KODZIE:** Warunek pętli sprawdza `buffer_rx.getSize() != 0`,
     *          gdzie `getSize()` zwraca CAŁKOWITĄ POJEMNOŚĆ bufora (50), a nie liczbę faktycznie
     *          zapisanych znaków (`getLength()`)! Gdy w buforze zabraknie `end_char`, pętla będzie
     *          czytać puste elementy (`'\0'`) aż zapełni wszystkie 100 bajtów `cmd_buffer`
     *          (bez gwarancji zakończenia znakiem `'\0'`).
     * @warning Statyczny `cmd_buffer` nie jest czyszczony między komendami — mogą w nim
     *          pozostawać stare znaki za końcem poprzedniej linii.
     */
    char *copy_from_fifo_to_buffer() {
        static std::array<char, 100> cmd_buffer;
        auto it = cmd_buffer.begin();
        disable_interrupts();
        // UWAGA (błąd): getSize() zwraca pojemność (50), nie długość danych (getLength()).
        while (buffer_rx.getSize() != 0 && it != cmd_buffer.end()) {
            *it = buffer_rx.get();
            if(*it == end_char) {
                *it = '\0';
                break;
            }
            it++;
        }
        enable_interrupts();
        return cmd_buffer.data();
    }
};