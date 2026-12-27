/**
 * @file Telemetry.hpp
 * @brief Deklaracja telemetrii binarnej wysyłanej przez UART oraz odbioru jednobajtowych komend ASCII.
 *
 * W prostych słowach:
 * Ten plik opisuje „głos” samochodu w stronę komputera. Samochód wysyła krótkie, upakowane
 * ramki z informacjami o kamerach, silniku i odległości, a w drugą stronę odbiera pojedyncze
 * znaki z klawiatury (np. `'r'` start, `'s'` stop, `'+'`/`'-'` zmiana gazu).
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/hal/IUart.hpp"

#include <cstdint>

namespace kitty {

/**
 * @class CommandListener
 * @brief Interfejs odbiorcy komend wyścigowych przychodzących przez UART.
 *
 * W prostych słowach:
 * To „słuchawka” dla poleceń takich jak start, stop czy reset. Klasa `Car` dziedziczy po niej,
 * żeby dowiedzieć się, że użytkownik wysłał komendę z komputera.
 */
class CommandListener {
public:
    /** @brief Wirtualny destruktor (poprawne niszczenie klas pochodnych, np. `Car`). */
    virtual ~CommandListener() = default;

    /** @brief Wywoływane po odebraniu komendy startu (`'r'`). */
    virtual void onStartRequested() {}
    /** @brief Wywoływane po odebraniu komendy zatrzymania (`'s'`). */
    virtual void onStopRequested() {}
    /** @brief Wywoływane po odebraniu komendy resetu parametrów (`'x'`). */
    virtual void onResetRequested() {}
};

/**
 * @struct TelemetryFrame
 * @brief Upakowana binarna ramka telemetrii (wersja 2, little-endian, 56 bajtów).
 *
 * W porównaniu do starej ramki 191-bajtowej usunięto pola enkoderów i dyferencjału;
 * każda kamera ma własny blok danych, a na końcu znajdują się wyjścia silnika i serwa.
 * Układ (56 bajtów):
 *   [0]      sync 0xAA
 *   [1]      sync 0x55
 *   [2]      wersja (2)
 *   [3]      flagi: bit0 jazda, bit1 aktywny wzorzec, bit2 pełny stop
 *   [4..7]   znacznik czasu [ms]
 *   [8..25]  kamera A: float pozycja, float pozycja filtrowana, float korelacja,
 *                       uint32 jasność, uint8 liczba przejść, uint8 poprawna
 *   [26..43] kamera B: identyczny układ
 *   [44..47] float wypełnienie silnika
 *   [48..51] float skręt serwa
 *   [52..53] uint16 odległość [mm] (0xFFFF = brak echa)
 *   [54]     etap zatrzymania (0..3)
 *   [55]     pole rezerwowe (0)
 *
 * W prostych słowach:
 * To jest jedna „paczka wiadomości” z samochodu do komputera. Każde pole leży pod stałym
 * adresem, więc program na komputerze potrafi od razu wskazać, gdzie są dane kamer, a gdzie gaz i skręt.
 */
#pragma pack(push, 1)
struct TelemetryFrame {
    uint8_t  sync0         = 0xAA;  ///< Pierwszy bajt synchronizacji ramki.
    uint8_t  sync1         = 0x55;  ///< Drugi bajt synchronizacji ramki.
    uint8_t  version       = 2;     ///< Wersja formatu ramki.
    uint8_t  flags         = 0;     ///< Flagi stanu (bit0 jazda, bit1 aktywny wzorzec, bit2 pełny stop).
    uint32_t timestampMs   = 0;     ///< Znacznik czasu utworzenia ramki [ms].

    float    positionA         = 0.0f; ///< Surowa pozycja linii z kamery A.
    float    filteredPositionA = 0.0f; ///< Przefiltrowana pozycja linii z kamery A.
    float    correlationA      = 0.0f; ///< Korelacja wzorca dla kamery A.
    uint32_t brightnessA       = 0;    ///< Średnia jasność klatki kamery A.
    uint8_t  crossingsA        = 0;    ///< Liczba przejść ciemne<->jasne w klatce kamery A.
    uint8_t  validA            = 0;    ///< Czy dane kamery A są poprawne (1 = tak, 0 = nie).

    float    positionB         = 0.0f; ///< Surowa pozycja linii z kamery B.
    float    filteredPositionB = 0.0f; ///< Przefiltrowana pozycja linii z kamery B.
    float    correlationB      = 0.0f; ///< Korelacja wzorca dla kamery B.
    uint32_t brightnessB       = 0;    ///< Średnia jasność klatki kamery B.
    uint8_t  crossingsB        = 0;    ///< Liczba przejść ciemne<->jasne w klatce kamery B.
    uint8_t  validB            = 0;    ///< Czy dane kamery B są poprawne (1 = tak, 0 = nie).

    float    throttle      = 0.0f;   ///< Aktualne wypełnienie silnika (przód).
    float    steering      = 0.0f;   ///< Aktualny kąt skręcania serwa.
    uint16_t distanceMm    = 0xFFFF; ///< Odległość z czujnika ultradźwiękowego [mm] (0xFFFF = brak echa).
    uint8_t  stopStage     = 0;      ///< Etap procedury zatrzymania (0..3).
    uint8_t  reserved      = 0;      ///< Pole rezerwowe (zawsze 0).
};
#pragma pack(pop)

static_assert(sizeof(TelemetryFrame) == 56, "TelemetryFrame layout must stay 56 bytes");

/**
 * @class Telemetry
 * @brief Wysyła binarne ramki telemetrii i dekoduje jednobajtowe komendy strojenia/sterowania ASCII.
 *
 * Mapa komend (zachowana zgodnie ze starym autem, gdzie ma to sens):
 *   `'r'` start wyścigu, `'s'` stop silników, `'x'` reset parametrów
 *   `'+'`/`'-'` targetThrottle +-0.05
 *   `'e'`/`'f'` servoDivider +-0.5
 *   `'g'`/`'h'` steeringTrim +-0.05
 *   `'k'`/`'l'` lineFilterAlpha +-0.05
 *   `'a'`/`'b'` cornerSpeedGain +-0.002
 *   `'9'`/`'0'` patternCorrelationThreshold +-0.01
 *   `'!'`/`'@'` crossingsBrightnessMultiplier +-0.05
 *   `'t'`     włącz/wyłącz telemetrię
 *
 * W prostych słowach:
 * Klasa wysyła w świat ramki z danymi samochodu, a w drugą stronę odbiera pojedyncze znaki
 * i od razu nimi kręci parametrami albo przekazuje start/stop/reset do `CommandListener`.
 */
class Telemetry {
public:
    /**
     * @brief Konstruktor modułu telemetrii.
     * @param uart Interfejs UART używany do wysyłania i odbierania danych.
     * @param params Referencja do parametrów modyfikowanych komendami ASCII.
     * @param listener Opcjonalny odbiorca komend wyścigowych (`nullptr`, jeśli brak).
     *
     * W prostych słowach:
     * Podpina telemetrię do portu UART, wspólnych parametrów i ewentualnego odbiorcy komend start/stop.
     */
    Telemetry(IUart& uart, Params& params, CommandListener* listener = nullptr);

    /**
     * @brief Podłącza callback odbioru UART (przerwanie RX).
     */
    void init();
    /**
     * @brief Ustawia odbiorcę komend wyścigowych.
     * @param listener Nowy odbiorca komend (może być `nullptr`).
     */
    void setListener(CommandListener* listener) { listener_ = listener; }

    /**
     * @brief Wysyła ramkę telemetrii jako surowe bajty.
     * @param frame Ramka do wysłania.
     */
    void send(const TelemetryFrame& frame);

    /**
     * @brief Obsługuje jeden odebrany bajt komendy ASCII. Udostępnione na potrzeby testów jednostkowych.
     * @param byte Odebrany znak komendy.
     */
    void handleCommand(uint8_t byte);

private:
    /**
     * @brief Statyczny mostek callbacku UART — przekazuje wywołanie do obiektu `Telemetry`.
     * @param context Wskaźnik do instancji `Telemetry` (przekazany przy rejestracji callbacku).
     * @param byte Odebrany bajt.
     */
    static void rxCallbackStatic(void* context, uint8_t byte);

    IUart&           uart_;     ///< Interfejs UART do wysyłania ramek i odbioru komend.
    Params&          params_;   ///< Parametry zmieniane komendami ASCII.
    CommandListener* listener_; ///< Odbiorca komend wyścigowych (może być `nullptr`).
};

} // namespace kitty
