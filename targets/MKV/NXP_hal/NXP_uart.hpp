/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of uart
 *
 */

/**
 * @file NXP_uart.hpp
 * @brief Sterownik interfejsu szeregowego UART dla NXP MKV z buforowaniem kołowym i obsługą DMA.
 *
 * Umożliwia asynchroniczne wysyłanie i odbieranie danych przez przerwania UART (`RingBuffer`),
 * przekierowanie odebranych bajtów do zewnętrznej funkcji zwrotnej (`redirectHandler`) oraz
 * szybkie wysyłanie większych bloków danych za pośrednictwem kontrolera DMA.
 *
 * W prostych słowach:
 * To „głos i słuch” naszego autka — pozwala mu rozmawiać z komputerem, wysyłać logi,
 * telemetrię i odbierać komendy sterujące przez kabel lub moduł bezprzewodowy,
 * nie zatrzymując przy tym reszty programu.
 */

#pragma once

#include "HALina.hpp"
#include "ring_buffer.h"
#include "NXP_gpio.hpp"
#include <type_traits>
#include "command_terminal/cyclicBuffer.hpp"
#include "NXP_DMA.h"


/**
 * @brief Implementacja interfejsu `halina::UART` z obsługą przerwań, FIFO i DMA TX.
 *
 * Klasa łączy dwa mechanizmy nadawania:
 * 1. Kolejkę pojedynczych bajtów w `txRingBuffer` (obsługiwaną przez przerwanie `TDRE`).
 * 2. Kolejkę większych bloków pamięci w `dmaData` (wysyłanych sprzętowo przez DMA bez obciążania CPU).
 *
 * W prostych słowach:
 * Odpowiada za sprawną komunikację szeregową w tle: małe napisy trafiają do bufora kołowego,
 * a duże paczki danych (np. wykresy z kamery) mogą lecieć prosto przez DMA, żeby procesor
 * miał czas na sterowanie autkiem.
 */
class NXP_Uart : public halina::UART {
public:
    /**
     * @brief Opis pojedynczego transferu źródłowego dla kontrolera DMA.
     *
     * @tparam T Typ pojedynczego elementu transferu (`uint8_t`, `uint16_t` lub `uint32_t`).
     *
     * W prostych słowach:
     * Mała „karteczka” z informacją dla DMA: skąd wziąć dane w pamięci, ile ich jest
     * oraz jaki jest rozmiar jednego elementu.
     */
    template <typename T>
    class DMAData {
    public:
        T* dataPointer;            ///< Wskaźnik na początek bufora danych do wysłania.
        uint32_t dataSize;         ///< Liczba elementów/bajtów do przesłania.
        uint8_t dataTypeInRegister ; ///< Kod rozmiaru transferu zgodny z rejestrem eDMA (`000`=8b, `001`=16b, `010`=32b).

        /**
         * @brief Tworzy deskryptor transferu DMA i automatycznie określa szerokość danych na podstawie typu `T`.
         *
         * @param dataPointer Wskaźnik na bufor danych źródłowych.
         * @param dataSize    Liczba danych do wysłania.
         *
         * W prostych słowach:
         * Pakuje adres bufora i jego długość oraz sam sprawdza, czy przesyłamy bajty,
         * liczby 16-bitowe czy 32-bitowe.
         */
        DMAData (T* dataPointer, uint32_t dataSize) : dataPointer(dataPointer), dataSize(dataSize) {
            // Kodowanie szerokości transferu wymagane przez sprzętowy rejestr TCD_ATTR w eDMA.
            if constexpr (std::is_same<T, uint8_t>::value) {
                dataTypeInRegister = 0b000u; // 8-bit
            } else if constexpr (std::is_same<T, uint16_t>::value) {
                dataTypeInRegister = 0b001u; // 16-bit
            } else if constexpr (std::is_same<T, uint32_t>::value) {
                dataTypeInRegister = 0b010u; // 32-bit
            }
        }

        /**
         * @brief Konstruktor domyślny tworzący pusty deskryptor transferu.
         *
         * W prostych słowach:
         * Inicjalizuje pusty wpis na potrzeby tablicy w buforze cyklicznym.
         */
        DMAData() : dataPointer(nullptr), dataSize(0), dataTypeInRegister(0) { }
    };
    UART_Type* uart;           ///< Wskaźnik na rejestr sprzętowy modułu UART (UART0..UART5).
    RingBuffer rxRingBuffer{}; ///< Bufor kołowy dla odebranych bajtów (gdy brak `redirectHandler`).
    RingBuffer txRingBuffer{}; ///< Bufor kołowy dla bajtów oczekujących na wysłanie przez przerwania.

private:
    uint32_t baudrate;  ///< Prędkość transmisji w bitach na sekundę (np. 115200).
    NXP_PORT& rxPin;    ///< Referencja do pinu odbiorczego RX.
    NXP_PORT& txPin;    ///< Referencja do pinu nadawczego TX.
    NXP_DMA& dmaTX;     ///< Referencja do kanału DMA obsługującego wysyłanie danych.

    bool DMAenable = false;  ///< Czy wysyłanie przez DMA jest aktualnie dozwolone.
    bool DMAworking = false; ///< Czy trwa aktualnie aktywny transfer DMA.

    constexpr static auto txBufferSize = 2048; ///< Rozmiar programowego bufora nadawczego [B].
    constexpr static auto rxBufferSize = 1024; ///< Rozmiar programowego bufora odbiorczego [B].

    uint8_t txBuffer[txBufferSize] = {0}; ///< Pamięć statyczna dla `txRingBuffer`.
    uint8_t rxBuffer[rxBufferSize] = {0}; ///< Pamięć statyczna dla `rxRingBuffer`.
public:
    /// Opcjonalny callback wywoływany w przerwaniu RX dla każdego odebranego bajtu (pomija `rxRingBuffer`).
    void (*redirectHandler)(uint8_t);
    /// Kolejka cykliczna przechowująca do 20 oczekujących paczek danych dla DMA.
    CyclicBuffer_data<DMAData<uint8_t>, 20> dmaData;

    /**
     * @brief Maski przerwań w rejestrze `UART->C2`.
     *
     * W prostych słowach:
     * Określa, o jakich zdarzeniach UART ma powiadamiać procesor (wolne miejsce na nadanie,
     * koniec wysyłania lub odebranie nowego bajtu).
     */
    enum class InterruptType : uint8_t {
        TX_EMPTY = UART_C2_TIE_MASK,     ///< Przerwanie pustego rejestru/FIFO nadajnika (TDRE).
        TX_COMPLETE = UART_C2_TCIE_MASK, ///< Przerwanie całkowitego zakończenia nadawania (TC).
        RX_FULL = UART_C2_RIE_MASK       ///< Przerwanie odebrania danych (RDRF).
    };

    /**
     * @brief Polecenia wstrzymania lub wznowienia korzystania z DMA dla nadawania.
     *
     * W prostych słowach:
     * Prosta komenda: zapauzuj wysyłanie przez DMA albo pozwól mu znowu pracować.
     */
    enum class ActionDMA {
        PAUSE,  ///< Wstrzymuje uruchamianie nowych transferów DMA.
        RESUME  ///< Wznawia uruchamianie transferów DMA (jeśli `dmaTX` jest gotowy).
    };

public:
    /**
     * @brief Ustawia funkcję przekierowania dla bajtów odbieranych w przerwaniu RX.
     *
     * @param redirectHandler Wskaźnik na funkcję przyjmującą pojedynczy odebrany bajt `uint8_t`
     *                        lub `nullptr`, aby wrócić do zapisu w `rxRingBuffer`.
     *
     * W prostych słowach:
     * Pozwala kazać UART-owi oddawać każdy odebrany znak od razu do konkretnego parsera
     * (np. terminala komend), zamiast odkładać go do zwykłego bufora.
     */
    void setRedirectHandler( void (*redirectHandler)(uint8_t)) {
        this->redirectHandler = redirectHandler;
    }

    /**
     * @brief Włącza wybrane przerwanie w rejestrze `UART->C2`.
     *
     * @param interrupt Typ przerwania do włączenia.
     *
     * W prostych słowach:
     * Mówi sprzętowi UART, żeby zaczął zgłaszać dany typ zdarzenia do procesora.
     */
    void enableInterrupt(InterruptType interrupt);

    /**
     * @brief Wyłącza wybrane przerwanie w rejestrze `UART->C2`.
     *
     * @param interrupt Typ przerwania do wyłączenia.
     *
     * W prostych słowach:
     * Wycisza wskazane powiadomienie z UART-u (np. gdy nie ma już nic do wysłania).
     */
    void disableInterrupt(InterruptType interrupt);

    /**
     * @brief Konstruktor sterownika UART.
     *
     * @param uart     Wskaźnik na instancję peryferium (`UART0`..`UART5`).
     * @param baudrate Docelowa prędkość transmisji [bps].
     * @param rxPin    Referencja do pinu RX.
     * @param txPin    Referencja do pinu TX.
     * @param dmaTX    Referencja do kanału DMA używanego przy wysyłaniu.
     *
     * W prostych słowach:
     * Tworzy obiekt portu szeregowego, rejestruje go w tablicy obsługi przerwań
     * i przygotowuje jego wewnętrzne bufory nadawcze i odbiorcze.
     */
    NXP_Uart(UART_Type* uart, uint32_t baudrate, NXP_PORT& rxPin, NXP_PORT& txPin, NXP_DMA& dmaTX);

    /**
     * @brief Konfiguruje zegar, piny, prędkość transmisji (SBR), FIFO oraz przerwania NVIC.
     *
     * W prostych słowach:
     * Uruchamia sprzętowy port UART i ustawia wszystkie jego parametry komunikacyjne.
     */
    void init() override;

    /**
     * @brief Statyczna funkcja zwrotna wywoływana po zakończeniu transferu DMA TX.
     *
     * @param args Wskaźnik na instancję `NXP_Uart` rzutowany na `uint32_t*`.
     *
     * W prostych słowach:
     * Kiedy DMA skończy wysyłać paczkę danych, ta funkcja oddaje sterowanie z powrotem
     * przerwaniom UART, żeby wysłać resztę kolejki.
     */
    static void DMAcallback(uint32_t* args);

    /**
     * @brief Inicjalizuje kanał DMA TX i łączy jego cel z rejestrem danych `uart->D`.
     *
     * W prostych słowach:
     * Przygotowuje DMA do bezpośredniego wrzucania bajtów do nadajnika UART bez udziału procesora.
     */
    void initDMA() ;

    /**
     * @brief Dodaje blok danych do kolejki wysyłania DMA i w razie wolnego łącza od razu uruchamia transmisję.
     *
     * @param dataPointer Wskaźnik na dane do wysłania (muszą pozostać ważne do zakończenia transferu!).
     * @param dataSize    Liczba bajtów do wysłania.
     *
     * W prostych słowach:
     * Zleca wysłanie dużej paczki bajtów „w tle” przez DMA.
     */
    void appendDMA(uint8_t* dataPointer, uint32_t dataSize);

    /**
     * @brief Pobiera kolejny deskryptor z kolejki `dmaData` i uruchamia sprzętowy transfer DMA.
     *
     * @return `true`, jeśli DMA zostało uruchomione; `false`, jeśli `DMAenable` jest wyłączone.
     *
     * W prostych słowach:
     * Przełącza nadajnik UART w tryb współpracy z DMA i każe mu wysłać następną paczkę z kolejki.
     */
    bool sendDma();

    /**
     * @brief Wstrzymuje lub wznawia obsługę wysyłania przez DMA.
     *
     * @param action `ActionDMA::PAUSE` lub `ActionDMA::RESUME`.
     *
     * W prostych słowach:
     * Pozwala chwilowo wstrzymać lub ponownie włączyć tryb szybkiego wysyłania przez DMA.
     */
    void actionDMA(ActionDMA action) {
        if (action == ActionDMA::RESUME) {
            if (dmaTX.getStatus()) {
                DMAenable = true;
            }
        } else if (action == ActionDMA::PAUSE) {
            DMAenable = false;
        }
    }

    /**
     * @brief Kopiuje blok bajtów do `txRingBuffer` i uruchamia przerwanie nadawcze (jeśli DMA nie pracuje).
     *
     * @param data   Wskaźnik na bufor źródłowy.
     * @param length Liczba bajtów do wysłania.
     *
     * W prostych słowach:
     * Wrzuca cały napis lub tablicę bajtów do kolejki wysyłania — reszta wyśle się sama w tle.
     */
    void write(void const* data, uint16_t length) override;

    /**
     * @brief Dodaje pojedynczy bajt do `txRingBuffer` i włącza wysyłanie przez przerwanie.
     *
     * @param data Bajt do wysłania.
     *
     * W prostych słowach:
     * Bezpiecznie wrzuca jeden znak do kolejki nadawczej portu szeregowego.
     */
    void write(uint8_t data) override;

    /**
     * @brief Odczytuje pojedynczy bajt z bufora odbiorczego `rxRingBuffer`.
     *
     * @return Odebrany bajt (lub poprzednia wartość zmiennej statycznej, jeśli bufor jest pusty).
     *
     * W prostych słowach:
     * Zdejmuje najstarszy odebrany znak z kolejki odbiorczej.
     */
    uint8_t read() override;

    /**
     * @brief Sprawdza, czy bufor odbiorczy `rxRingBuffer` jest pusty.
     *
     * @return `true`, jeśli brak nieprzeczytanych danych.
     *
     * W prostych słowach:
     * Pozwala zapytać, czy przyszło coś nowego po porcie szeregowym.
     */
    bool isBufferEmpty();

    /**
     * @brief Zwraca liczbę bajtów oczekujących w buforze odbiorczym.
     *
     * @return Liczba nieodczytanych bajtów w `rxRingBuffer`.
     *
     * W prostych słowach:
     * Mówi, ile znaków czeka już w kolejce do przeczytania.
     */
    uint16_t getBufferLevel();

    /**
     * @brief Czyści zawartość bufora odbiorczego `rxRingBuffer`.
     *
     * W prostych słowach:
     * Wyrzuca wszystkie stare, nieprzeczytane bajty z kolejki odbiorczej.
     */
    void flushRxBuffer();

    /**
     * @brief Odczytuje określoną liczbę bajtów z `rxRingBuffer` do podanego bufora.
     *
     * @param buffer Wskaźnik na bufor docelowy.
     * @param length Liczba bajtów do odczytania (wykonywane tylko, jeśli w buforze jest ich wystarczająco dużo).
     *
     * W prostych słowach:
     * Przepisuje naraz całą paczkę odebranych bajtów do własnej tablicy.
     */
    void read(uint8_t* buffer, uint16_t length);

    /**
     * @brief Funkcja cykliczna (niezaimplementowana).
     *
     * W prostych słowach:
     * Zarezerwowane miejsce na przyszłą okresową obsługę UART-u.
     */
    static void proc();
};