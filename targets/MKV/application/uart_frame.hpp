/**
 * @file uart_frame.hpp
 * @brief Parser prostych ramek binarnych odbieranych przez interfejs UART.
 *
 * Definiuje klasę `UART_Frame` realizującą maszynę stanów rozpoznającą ramki
 * o strukturze:
 * `[0xFF, 0xFF, 0xFF, 0xFF] [dane (do 256 bajtów, bez 0xFF)] [0xFF]`.
 * Po odebraniu poprawnej ramki wywoływany jest callback `OnDataReceived`.
 *
 * W prostych słowach:
 * Dane przez UART płyną jako niekończący się strumień bajtów. Ta klasa wyłapuje
 * z tego strumienia początek wiadomości (cztery bajty `0xFF`), zbiera treść
 * i po zobaczeniu znaku końca (`0xFF`) oddaje gotową paczkę dalej do aplikacji.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#pragma once

/**
 * @brief Typ funkcji zwrotnej wywoływanej po skompletowaniu poprawnej ramki UART.
 *
 * @param data   Wskaźnik na wewnętrzny bufor z odebraną treścią ramki (ważny tylko w trakcie callbacku!).
 * @param length Liczba bajtów danych w ramce (bez nagłówka i bajtu kończącego).
 *
 * W prostych słowach:
 * To „adresat”, do którego parser dostarczy gotową wiadomość, gdy tylko ją złoży.
 */
typedef void (*OnDataReceived)(uint8_t* data, size_t length);

/**
 * @brief Maszyna stanów deserializująca ramki binarne ze strumienia bajtów UART.
 *
 * Format ramki:
 * - nagłówek początkowy (`startOfFrame`): 4 kolejne bajty `0xFF`,
 * - ładunek użyteczny (`dataBuffer`): do 256 bajtów różnych od `0xFF`,
 * - znacznik końca (`endOfFrame`): pojedynczy bajt `0xFF`.
 *
 * W prostych słowach:
 * Klasa pilnuje, czy akurat czekamy na start nowej paczki, czy już zbieramy
 * jej zawartość, a po odebraniu końca przekazuje gotowe dane do callbacku.
 */
class UART_Frame {
  private:
    /// Sekwencja 4 bajtów oznaczająca początek ramki (`FF FF FF FF`).
    constexpr static uint8_t startOfFrame[] = {0xFF, 0xFF, 0xFF, 0xFF};
    /// Bajt kończący ramkę (`FF`). Wewnątrz danych nie może wystąpić wartość `0xFF`.
    constexpr static uint8_t endOfFrame = 0xFF;

    uint8_t dataBuffer[256] = {0}; ///< Bufor gromadzący bajty ładunku bieżącej ramki.
    size_t dataCount = 0;          ///< Liczba bajtów zapisanych dotąd w `dataBuffer`.

    size_t frameIndex = 0;         ///< Licznik kolejno dopasowanych bajtów nagłówka `startOfFrame`.

    /**
     * @brief Stany wewnętrznej maszyny stanów parsera ramek.
     *
     * W prostych słowach:
     * Parser może być w jednym z dwóch trybów: albo poluje na nagłówek startowy,
     * albo zapisuje właściwe dane ramki.
     */
    enum class State {
        RECEIVING_HEADER, ///< Oczekiwanie na sekwencję 4 bajtów `0xFF`.
        RECEIVING_DATA,   ///< Odbieranie danych ramki aż do bajtu `0xFF` lub przepełnienia bufora.
    } state = State::RECEIVING_HEADER;

    OnDataReceived onDataReceived; ///< Funkcja zwrotna wywoływana po odebraniu pełnej ramki.
  
  public:
    /**
     * @brief Konstruktor parsera ramek UART.
     *
     * @param onDataReceived Wskaźnik na funkcję wywoływaną po skompletowaniu ramki.
     *
     * W prostych słowach:
     * Tworzy parser i zapamiętuje, jaką funkcję ma zawołać za każdym razem,
     * gdy uda się odebrać całą wiadomość.
     */
    UART_Frame(OnDataReceived onDataReceived) : onDataReceived(onDataReceived) {}

    /**
     * @brief Przetwarza kolejną porcję bajtów odebranych z UART.
     *
     * @param data   Wskaźnik na tablicę odebranych bajtów.
     * @param length Liczba bajtów do przetworzenia.
     *
     * @note Bajty można podawać porcjami dowolnej wielkości (nawet po 1 bajcie naraz) —
     *       stan parsera jest zachowywany między wywołaniami.
     *
     * W prostych słowach:
     * Podaje surowe bajty z portu szeregowego do maszyny stanów, która krok po kroku
     * składa z nich kompletne ramki.
     */
    void deserialize(const uint8_t* data, size_t length);

  private:
    /**
     * @brief Obsługuje pojedynczy bajt w stanie oczekiwania na nagłówek (`RECEIVING_HEADER`).
     *
     * @param data Aktualnie analizowany bajt.
     *
     * W prostych słowach:
     * Zlicza kolejne bajty `0xFF`. Gdy trafią się cztery z rzędu, przełącza parser
     * na odbieranie właściwej treści ramki.
     */
    void handleHeaderReception(uint8_t data);

    /**
     * @brief Obsługuje pojedynczy bajt w stanie odbierania treści (`RECEIVING_DATA`).
     *
     * @param data Aktualnie analizowany bajt.
     *
     * W prostych słowach:
     * Dopisuje bajt do bufora albo — jeśli to znak końca `0xFF` — zamyka ramkę
     * i przekazuje zebrane dane dalej.
     */
    void handleIncomingDataReception(uint8_t data);
  };