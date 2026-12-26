/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_adc.hpp
 * @brief Nagłówek sterownika szybkiego przetwornika analogowo-cyfrowego HSADC dla MKV58F24.
 *
 * Moduł opakowuje bibliotekę `fsl_hsadc.h` i dzieli każdy moduł HSADC na dwa podprzetworniki
 * (`Converter::Type::A` i `B`), z których każdy obsługuje do 8 próbek (łącznie 16 slotów).
 *
 * W prostych słowach:
 * To jest „woltomierz” naszego autka NXP Cup. Zamienia napięcie analogowe z czujników
 * (przede wszystkim z kamery liniowej widzącej trasę) na liczby cyfrowe, które program
 * może dalej analizować.
 */

#pragma once

#include "HALina.hpp"
#include "fsl_hsadc.h"
#include "NXP_gpio.hpp"

using ADC_Channel = uint16_t;
using ADC_Mux = uint16_t;

/**
 * @class NXP_ADC
 * @brief Implementacja interfejsu `halina::ADC` dla modułów HSADC0 i HSADC1.
 *
 * W prostych słowach:
 * Pozwala zarejestrować listę pomiarów (próbek), uruchomić ich skanowanie jednym poleceniem
 * i automatycznie zapisać wyniki do bufora, gdy przetwornik skończy pracę (w przerwaniu).
 */
class NXP_ADC : public halina::ADC{
public:
    /**
     * @enum ChannelSingleEnded
     * @brief Kodowanie kanałów single-ended przetwornika HSADC (Reference Manual, str. 1026).
     *
     * Starsze 4 bity (`<< 4`) przechowują numer kanału (0..15), a młodsze 4 bity
     * wybierają podsieć multipleksera dla kanałów 6 i 7 (`channel67MuxNumber`).
     *
     * W prostych słowach:
     * Lista wszystkich możliwych „gniazdek” pomiarowych przetwornika A i B — zakodowana tak,
     * żeby w jednym bajcie zmieścił się numer kanału i ewentualny przełącznik wejść.
     */
    // page 1026 from reference manual
    enum class ChannelSingleEnded : uint8_t {
        // Kanały konwertera A (bezpośrednie)
                A_CH0 = 0u << 4u, A_CH1 = 1u << 4u, A_CH2 = 2u << 4u, A_CH3 = 3u << 4u, A_CH4 = 4u << 4u, A_CH5 = 5u << 4u,
        // Kanały konwertera A współdzielone na multiplekserze kanału 6
                A_CH6 = 6u << 4u,
        A_CH8 = A_CH6 | 1u, A_CH10 = A_CH6 | 2u, A_CH12 = A_CH6 | 3u, A_CH14 = A_CH6 | 4u, A_CH16 = A_CH6 | 5u, A_CH18 = A_CH6 | 6u,
        // Kanały konwertera A współdzielone na multiplekserze kanału 7
                A_CH7 = 7u << 4u,
        A_CH9 = A_CH7 | 1u, A_CH11 = A_CH7 | 2u, A_CH13 = A_CH7 | 3u, A_CH15 = A_CH7 | 4u, A_CH17 = A_CH7 | 5u,
        // Kanały konwertera B (bezpośrednie)
                B_CH0 = 8u << 4u, B_CH1 = 9u << 4u, B_CH2 = 10u << 4u, B_CH3 = 11u << 4u, B_CH4 = 12u << 4u, B_CH5 = 13u << 4u,
        // Kanały konwertera B współdzielone na multiplekserze kanału 14 (CH6 konwertera B)
                B_CH6 = 14u << 4u,
        B_CH8 = B_CH6 | 1u, B_CH10 = B_CH6 | 2u, B_CH12 = B_CH6 | 3u, B_CH14 = B_CH6 | 4u, B_CH16 = B_CH6 | 5u, B_CH18 = B_CH6 | 6u,
        // Kanały konwertera B współdzielone na multiplekserze kanału 15 (CH7 konwertera B)
                B_CH7 = 15u << 4u,
        B_CH9 = B_CH7 | 1u, B_CH11 = B_CH7 | 2u, B_CH13 = B_CH7 | 3u, B_CH15 = B_CH7 | 4u, B_CH17 = B_CH7 | 5u
    };

    class Sample;

    /**
     * @class Converter
     * @brief Reprezentacja połowy modułu HSADC (konwerter A lub B) z buforem 8 próbek.
     *
     * W prostych słowach:
     * Każdy moduł HSADC ma dwie „głowice” pomiarowe (A i B). Jedna głowica może wykonać
     * serię do 8 pomiarów jeden po drugim i przechować wyniki w tablicy `conversionValues`.
     */
    class Converter {
        friend class NXP_ADC;
    public:
        /**
         * @enum Type
         * @brief Wybór podprzetwornika w obrębie jednego modułu HSADC.
         *
         * W prostych słowach:
         * Pozwala wskazać, czy pracujemy na części A, czy B przetwornika.
         */
        enum class Type : uint16_t {
            A = kHSADC_ConverterA,
            B = kHSADC_ConverterB
        };

    private:
        Type type;                                  ///< Typ konwertera (A lub B).
        uint8_t samplesCount = 0;                   ///< Liczba dodanych próbek w sekwencji skanowania (0..8).
        std::array<Sample *, 8> samples{};          ///< Wskaźniki na skonfigurowane próbki (maks. 8).
        uint16_t conversionValues[8] = {0};         ///< Wyniki ostatniego skanowania (surowe wartości z rejestrów).
        void (*converterHandler)(uint8_t){};        ///< Callback wywoływany po zakończeniu skanu konwertera.

    public:
        /**
         * @brief Konstruktor konwertera określonego typu (A lub B).
         * @param type Wybrany podprzetwornik.
         */
        Converter(Type type) : type(type) { }

        /**
         * @brief Dodaje próbkę do kolejki skanowania konwertera, jeśli jest jeszcze miejsce.
         * @param sample Wskaźnik na obiekt próbki.
         * @return `true` jeśli dodano próbkę, `false` gdy bufor 8 slotów jest pełny.
         */
        bool appendSample(Sample *sample);

        /**
         * @brief Ustawia domyślną konfigurację konwertera, włącza jego zasilanie i czeka na gotowość.
         * @param baseAdc Wskaźnik na moduł sprzętowy (`HSADC0` lub `HSADC1`).
         */
        void init(HSADC_Type* baseAdc);
    };

    /**
     * @class Sample
     * @brief Pojedyncza konfiguracja próbki (pin analogowy + kanał + przypisany konwerter).
     *
     * W prostych słowach:
     * Opisuje jeden konkretny pomiar: którą nóżkę procesora podłączyć i do którego kanału
     * przetwornika A lub B trafia sygnał.
     */
    class Sample {
    private:
        bool initialised = false;      ///< Chroni przed wielokrotną konfiguracją multipleksera tego samego pinu.
        NXP_PORT pinMux;               ///< Konfiguracja pinu analogowego.
        ChannelSingleEnded channel;    ///< Wybrany kanał i podsieć MUX67.
    public:
        Converter::Type converterType; ///< Automatycznie dobrany konwerter (A lub B) na podstawie kanału.

    public:
        /**
         * @brief Konstruktor próbki automatycznie wybierający konwerter A lub B.
         * @param pinMux Konfiguracja multipleksera pinu.
         * @param channel Kanał pomiarowy HSADC.
         *
         * W prostych słowach:
         * Łączy fizyczną nóżkę z kanałem pomiarowym i sam sprawdza, czy należy on do części A, czy B.
         */
        Sample (NXP_PORT& pinMux, ChannelSingleEnded channel): pinMux(pinMux), channel(channel){
            if (static_cast<uint8_t>(channel) <= static_cast<uint8_t>(ChannelSingleEnded::A_CH18)) {
                converterType = Converter::Type::A;
            } else {
                converterType = Converter::Type::B;
            }
        }

        /**
         * @brief Konfiguruje sprzętowy slot próbki w rejestrach modułu HSADC.
         * @param baseAdc Wskaźnik na moduł sprzętowy HSADC.
         * @param indexInRegisterSample Indeks slotu próbki (0..7 dla A, 8..15 dla B).
         */
        void init(HSADC_Type* baseAdc, uint8_t indexInRegisterSample);
    };

    /// Indeks próbki (15) użyty do włączenia przerwania gotowości wyniku w `init()`.
    constexpr static auto sampleMask = 15U;

private:
    HSADC_Type* baseAdc; ///< Wskaźnik na rejestr bazowy `HSADC0` lub `HSADC1`.

    Converter A = {Converter::Type::A}; ///< Podprzetwornik A (sloty próbek 0..7).
    Converter B = {Converter::Type::B}; ///< Podprzetwornik B (sloty próbek 8..15).

public:
    /**
     * @brief Konstruktor rejestrujący moduł HSADC i callbacki końca skanu dla A i B.
     * @param baseAdc `HSADC0` lub `HSADC1`.
     * @param converterAHandler Funkcja zwrotna dla konwertera A.
     * @param converterBHandler Funkcja zwrotna dla konwertera B.
     *
     * W prostych słowach:
     * Tworzy obsługę konkretnego przetwornika i zapisuje, kogo powiadomić po zakończeniu pomiarów.
     */
    NXP_ADC(HSADC_Type* baseAdc, void (*converterAHandler)(uint8_t), void (*converterBHandler)(uint8_t));

    /**
     * @brief Dopisuje próbkę do odpowiedniego podprzetwornika (A lub B).
     * @param sample Wskaźnik na próbkę.
     * @return Zwraca `true` dla poprawnych typów konwertera (patrz `@warning` w `.cpp`).
     *
     * W prostych słowach:
     * Dodaje kolejny pomiar do listy zadań przetwornika.
     */
    bool appendSample(Sample *sample);

    /**
     * @brief Odczytuje 8 wyników z rejestrów sprzętowych HSADC i wywołuje callback konwertera.
     * @param converterType Wybrany podprzetwornik (A lub B).
     *
     * W prostych słowach:
     * Przepisuje świeżo zmierzone liczby z rejestrów procesora do bufora w pamięci RAM
     * i informuje użytkownika (np. sterownik kamery), że wyniki są gotowe.
     */
    void saveData(Converter::Type converterType);

    /**
     * @brief Inicjalizuje moduł HSADC, wszystkie próbki, zegar, NVIC oraz przerwania końca skanu.
     *
     * W prostych słowach:
     * Uruchamia cały sprzętowy woltomierz i przygotowuje go do pracy na przerwaniach.
     */
    void init() override;

    /**
     * @brief Zwraca wskaźnik na 8-elementowy bufor ostatnich wyników wybranego konwertera.
     * @param converterType Konwerter A lub B.
     * @return Wskaźnik na tablicę `conversionValues[8]` lub `nullptr` przy błędnym typie.
     *
     * W prostych słowach:
     * Udostępnia tablicę z ostatnimi ośmioma odczytami napięcia.
     */
    uint16_t *getBufferValues(Converter::Type converterType);

    /**
     * @brief Programowo wyzwala rozpoczęcie serii pomiarów (skanu) na aktywnym konwerterze.
     *
     * W prostych słowach:
     * Naciska wirtualny przycisk „mierz teraz!” w przetworniku ADC.
     */
    void startConversion() override;
};