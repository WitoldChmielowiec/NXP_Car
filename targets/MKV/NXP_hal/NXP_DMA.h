/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_DMA.h
 * @brief Nagłówek sterownika kontrolera DMA (Direct Memory Access) dla mikrokontrolera MKV58F24.
 *
 * Moduł realizuje warstwę sprzętową (HALina) pozwalającą na konfigurację kanałów DMA0
 * oraz multipleksera DMAMUX0 w celu wykonywania transferów danych bez obciążania rdzenia CPU.
 *
 * W prostych słowach:
 * Ten plik opisuje narzędzie do „kopiowania danych w tle”. Dzięki DMA procesor w naszym
 * autonomicznym autku NXP Cup może zająć się liczeniem toru jazdy i sterowaniem silnikami,
 * zamiast tracić czas na ręczne przenoszenie każdego bajtu (np. do portu UART).
 */

#pragma once

#include <cstdint>
#include "MKV58F24.h"
#include "HALinia_DMA.h"

/**
 * @class NXP_DMA
 * @brief Sterownik pojedynczego kanału kontrolera DMA0 dla MKV58F24.
 *
 * Dziedziczy prywatnie po interfejsie `HALina_DMA` i udostępnia podstawowe operacje
 * inicjalizacji kanału, mapowania źródła żądania w DMAMUX, ustawiania adresów źródła/celu
 * oraz obsługi przerwania zakończenia transferu (major loop).
 *
 * W prostych słowach:
 * Obiekt tej klasy reprezentuje jeden niezależny „kurierski” kanał DMA, który potrafi
 * sam przekopiować wskazaną porcję bajtów z pamięci do urządzenia peryferyjnego (lub odwrotnie)
 * i zawołać funkcję zwrotną (callback), gdy skończy pracę.
 *
 * @note Klasa dziedziczy prywatnie po `HALina_DMA` (brak słowa kluczowego `public`).
 */
class NXP_DMA : HALina_DMA {
private:
    int8_t channel = 0;                 ///< Numer przydzielonego kanału DMA (0..31) lub -1 przy błędzie.
    dma_request_source_t source;        ///< Źródło żądania sprzętowego DMA w multiplekserze DMAMUX.
    bool initialised = false;           ///< Flaga informująca, czy znaleziono poprawny kanał dla źródła.
public:
    uint32_t* args;                     ///< Wskaźnik na dane użytkownika przekazywane do funkcji zwrotnej.
    void (*callbackHandler)(uint32_t* args) = nullptr; ///< Wskaźnik na funkcję wywoływaną po zakończeniu transferu.

public:
    /**
     * @brief Konstruktor rezerwujący kanał DMA dla podanego źródła żądania.
     * @param source Identyfikator źródła żądania DMA (np. UART, timer, SPI).
     *
     * W prostych słowach:
     * Wybiera wolny kanał DMA odpowiedni dla wybranego modułu i zapamiętuje, że ten obiekt
     * będzie odpowiadał za jego obsługę w przerwaniach.
     */
    NXP_DMA(dma_request_source_t source);

    /**
     * @brief Sprawdza, czy kanał DMA został pomyślnie przydzielony w konstruktorze.
     * @return `true` jeśli obiekt jest poprawnie zainicjalizowany, `false` w przeciwnym razie.
     *
     * W prostych słowach:
     * Mówi, czy udało się zarezerwować kanał DMA i czy można bezpiecznie z niego korzystać.
     */
    inline bool getStatus() {
        return initialised;
    }

    /**
     * @brief Włącza zegary DMA/DMAMUX, mapuje źródło i uruchamia przerwanie NVIC.
     * @param callbackHandler Funkcja wywoływana po zakończeniu głównej pętli transferu.
     * @param args Wskaźnik na argumenty przekazywane do `callbackHandler`.
     *
     * W prostych słowach:
     * Uruchamia sprzętowe „zasilanie” modułu DMA, łączy kanał z konkretnym urządzeniem
     * i podłącza dzwonek (przerwanie), który powiadomi program o zakończeniu kopiowania.
     */
    void init(void (*callbackHandler)(uint32_t* args), uint32_t* args) ;

    /**
     * @brief Aktywuje sprzętowe żądania transferu na bieżącym kanale DMA (`DMA0->ERQ`).
     *
     * W prostych słowach:
     * Otwiera bramkę, przez którą urządzenie może poprosić kanał DMA o rozpoczęcie wysyłania danych.
     */
    void enableRequest();

    /**
     * @brief Ustawia domyślną konfigurację deskryptora transferu (TCD) w trybie 8-bitowym.
     *
     * W prostych słowach:
     * Konfiguruje podstawowe zasady kopiowania: czytaj bajt po bajcie z rosnących adresów
     * w pamięci, zapisuj pod ten sam adres urządzenia, a po skończeniu zgłoś przerwanie.
     */
    void setInitialValues();

    /**
     * @brief Ustawia adres docelowy transferu (`TCD.DADDR`).
     * @param address Fizyczny adres rejestru lub bufora docelowego.
     *
     * W prostych słowach:
     * Wskazuje, dokąd DMA ma wrzucać kopiowane dane (np. rejestr nadawczy portu UART).
     */
    void setDestinationAddress(uint32_t address);

    /**
     * @brief Ustawia adres źródłowy oraz liczbę bajtów do przesłania (`SADDR`, `BITER`, `CITER`).
     * @param address Adres początkowy bufora źródłowego w pamięci.
     * @param bytesCount Liczba bajtów (iteracji pętli głównej) do wysłania.
     *
     * W prostych słowach:
     * Wskazuje, skąd DMA ma brać dane (np. tablicę z logami) i ile bajtów ma wysłać.
     */
    void setSourceAddress(uint32_t address, uint32_t bytesCount);

    /**
     * @brief Zwraca statyczny obiekt pustego (nieużywanego) kanału DMA.
     * @return Referencja do współdzielonego obiektu `emptyDMA`.
     *
     * W prostych słowach:
     * Zwraca „zaślepkę” DMA, którą można przekazać tam, gdzie kod wymaga referencji,
     * ale w rzeczywistości nie chcemy korzystać z transferów DMA.
     */
    static NXP_DMA& emptyDMA();
};
