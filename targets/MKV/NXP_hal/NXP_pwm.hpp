/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of pwm driver
 *
 */

/**
 * @file NXP_pwm.hpp
 * @brief Sterownik sprzętowego generatora PWM opartego na module FTM mikrokontrolera NXP MKV.
 *
 * Plik zawiera klasę `NXP_PWM` do konfiguracji pojedynczego kanału timera FlexTimer (FTM)
 * w trybie PWM oraz pomocniczą klasę filtracji cyfrowej `PWM_Filter` (filtr FIR 25-rządowy
 * i średnia ruchoma).
 *
 * W prostych słowach:
 * PWM (modulacja szerokości impulsu) to sposób sterowania prędkością silników oraz kątem
 * skrętu serwa poprzez bardzo szybkie włączanie i wyłączanie napięcia. Ta klasa pozwala
 * wygodnie ustawiać częstotliwość i długość tych impulsów na nóżkach mikrokontrolera.
 */
#pragma once

#include "HALina.hpp"
#include "clock_config.h"
#include "NXP_gpio.hpp"

class Kitty;

/**
 * @brief Sterownik pojedynczego kanału PWM na peryferium FlexTimer (FTM).
 *
 * Pozwala ustawiać wypełnienie sygnału jako ułamek z zakresu `[0.0f, 1.0f]`
 * (używane przez silniki) albo bezpośrednią liczbę taktów timera (używane przez serwo).
 *
 * W prostych słowach:
 * Reprezentuje jedno wyjście PWM z mikrokontrolera — może sterować np. jednym kierunkiem
 * silnika albo sygnałem sterującym serwa skrętu.
 */
class NXP_PWM {
private:
    FTM_Type* ftm;              ///< Wskaźnik na rejestr sprzętowego timera FTM (FTM0..FTM3).
    NXP_PORT& port;             ///< Referencja do konfiguracji pinu wyjściowego (multiplekser).

    uint32_t frequency;         ///< Docelowa częstotliwość sygnału PWM w hercach [Hz].
    uint8_t dividerIndex = 0;   ///< Indeks wybranego preskalera w tablicy `dividers` (0..7).
    uint16_t modulo = 0;        ///< Wartość rejestru `MOD` określająca długość jednego okresu w taktach.
    float currentValue = 0;     ///< Ostatnio ustawione wypełnienie z zakresu `[0.0f, 1.0f]`.
    uint16_t channel = 0;       ///< Numer kanału wewnątrz wybranego timera FTM.

    /// Dostępne dzielniki częstotliwości (preskalery) modułu FTM — odpowiadają wartości `FTM_SC_PS(i)`.
    constexpr static uint8_t dividers[8] = {1, 2, 4, 8, 16, 32, 64, 128};
public:
    /**
     * @brief Konstruktor kanału PWM.
     *
     * @param ftm       Wskaźnik na instancję timera FTM (np. `FTM0`, `FTM1`).
     * @param port      Referencja do pinu `NXP_PORT`, na którym ma pojawić się sygnał PWM.
     * @param channel   Numer kanału timera FTM.
     * @param frequency Żądana częstotliwość sygnału PWM w Hz.
     *
     * W prostych słowach:
     * Tworzy konfigurację wyjścia PWM, zapisując który timer, który kanał, który pin
     * i jaką częstotliwość będziemy wykorzystywać.
     */
    NXP_PWM(FTM_Type* ftm, NXP_PORT& port, uint8_t channel, uint32_t frequency) :
            ftm(ftm), port(port), frequency(frequency), channel(channel){ }

    /**
     * @brief Ustawia współczynnik wypełnienia sygnału PWM.
     *
     * @param dutyCycle Wypełnienie z zakresu `[0.0f, 1.0f]` (przycinane do tego przedziału).
     *
     * W prostych słowach:
     * Ustawia procent czasu, przez który sygnał jest w stanie wysokim (np. `0.5f` = 50% mocy).
     */
    void setDutyCycle(float dutyCycle);

    /**
     * @brief Zwraca ostatnio ustawione wypełnienie PWM.
     *
     * @return Wartość z zakresu `[0.0f, 1.0f]`.
     *
     * W prostych słowach:
     * Mówi, jaki procent wypełnienia został ostatnio zadany na tym kanale.
     */
    float getDutyCycle();

    /**
     * @brief Konfiguruje sprzętowy timer FTM, preskaler, rejestr MOD oraz multiplekser pinu.
     *
     * W prostych słowach:
     * Uruchamia timer na mikrokontrolerze i dobiera takie dzielniki zegara, żeby uzyskać
     * żądaną częstotliwość PWM z jak najlepszą rozdzielczością.
     */
    void init();

    /**
     * @brief Zwraca numer kanału FTM przypisanego do tego obiektu.
     *
     * @return Numer kanału (uint8_t).
     *
     * W prostych słowach:
     * Podaje numer wyjścia wewnątrz sprzętowego timera FTM.
     */
    uint8_t getChannel(){return channel;}

    /**
     * @brief Zwraca liczbę taktów licznika FTM na sekundę po uwzględnieniu preskalera.
     *
     * @return Częstotliwość taktowania licznika FTM w Hz.
     *
     * @note Wykorzystywane m.in. przez `NXP_Servo` do dokładnego przeliczenia czasu impulsu
     *       (1 ms / 1,5 ms / 2 ms) na surową wartość rejestru `CnV`.
     *
     * W prostych słowach:
     * Pozwala dowiedzieć się, jak szybko „tyka” zegar timera po podzieleniu go przez preskaler,
     * dzięki czemu inne moduły (np. serwo) mogą precyzyjnie odmierzać czas impulsu.
     */
    uint32_t getTicksPerSecond() {
        return CLOCK_GetFreq(kCLOCK_FastPeriphClk) / dividers[dividerIndex];
    }

    /**
     * @brief Bezpośrednio wpisuje surową długość impulsu (w taktach timera) do rejestru `CnV`.
     *
     * @param period  Liczba taktów stanu wysokiego (przycinana do `[0, modulo]`).
     * @param channel Numer kanału FTM do zaktualizowania.
     *
     * W prostych słowach:
     * Zamiast podawać wypełnienie w procentach, pozwala wpisać dokładną liczbę „tyknięć”
     * timera dla stanu wysokiego — przydaje się przy precyzyjnym sterowaniu serwem.
     */
    void setRawPeriod( uint16_t period, uint8_t channel) {
        ftm->CONTROLS[channel].CnV = FTM_CnV_VAL(std::clamp(period, (uint16_t)0, modulo));
    }


};

/**
 * @brief Filtr cyfrowy do wygładzania sygnałów (filtr FIR stałoprzecinkowy oraz średnia ruchoma).
 *
 * Klasa zawiera bufor kołowy dla 25-współczynnikowego filtru FIR (współczynniki skalowane
 * o `2^16`, wynik dzielony przez przesunięcie bitowe `>> 16`) oraz metodę `runningAverage`
 * liczącą średnią ruchomą z 20 próbek.
 *
 * @note W bieżącym kodzie `NXP_Motor` pole `filter` jest zadeklarowane, lecz nieużywane.
 *
 * W prostych słowach:
 * To zestaw prostych filtrów matematycznych do „uspokajania” skaczących pomiarów
 * lub sygnałów sterujących (usuwają nagłe szpilki i szum).
 */
class PWM_Filter{
private:
    static constexpr auto tapNumber = 25; ///< Liczba współczynników (rzędów) filtru FIR.
    constexpr static auto NUMPR = 20;     ///< Długość okna średniej ruchomej.
    /// Symetryczne współczynniki filtru FIR (Q16 — skalowane przez 65536).
    int32_t filterTapsArray[tapNumber] = {1949, 2709, -1061, -71, 939, -1477, 1453, -661, -908,
                                          2992,-5110,6681,25501,6681,-5110,2992,-908,-661,1453,-1477,939,-71,-1061,2709,1949};

    int32_t historicalSamples[tapNumber]; ///< Bufor kołowy przechowujący ostatnie próbki wejściowe.
    uint16_t lastSamplesIndex;            ///< Indeks zapisu kolejnej próbki w buforze kołowym.

public:
    /**
     * @brief Zeruje bufor próbek historycznych oraz indeks zapisu.
     *
     * W prostych słowach:
     * Czyści pamięć filtru przed rozpoczęciem zbierania nowych pomiarów.
     */
    void init(){
        for(auto i = 0; i < tapNumber; ++i){
            historicalSamples[i] = 0;
        }
        lastSamplesIndex = 0;
    }

    /**
     * @brief Dodaje nową próbkę do bufora kołowego filtru FIR.
     *
     * @param sample Nowa próbka wejściowa.
     *
     * W prostych słowach:
     * Wrzuca kolejną liczbę do bufora, nadpisując najstarszą próbkę po zapełnieniu tablicy.
     */
    void putSample(int32_t sample){
        historicalSamples[lastSamplesIndex++] = sample;
        if(lastSamplesIndex == tapNumber){
            lastSamplesIndex = 0;
        }
    }

    /**
     * @brief Oblicza bieżącą próbkę wyjściową filtru FIR.
     *
     * @return Przefiltrowana wartość po przesunięciu bitowym `>> 16` (dzielenie przez 65536).
     *
     * W prostych słowach:
     * Mnoży ostatnie 25 próbek przez wagi filtru, sumuje je i przeskalowuje wynik,
     * zwracając wygładzoną wartość.
     */
    int64_t getSample(){
        int64_t result = 0;
        int index = lastSamplesIndex;
        for(auto i = 0; i < tapNumber; ++i) {
            index = index != 0 ? index-1 : tapNumber-1;
            result += (int64_t)historicalSamples[index] * filterTapsArray[i];
        };
        return result >> 16; // Skalowanie powrotne z formatu stałoprzecinkowego Q16.
    }

    /**
     * @brief Wygładza przekazaną wartość przy użyciu średniej ruchomej z 20 ostatnich próbek.
     *
     * @param value Wskaźnik na wartość wejściową; w to samo miejsce zapisywana jest obliczona średnia.
     *
     * @warning Tablica `avg` jest zadeklarowana jako `static`, więc jest współdzielona między
     *          wszystkimi instancjami `PWM_Filter` — używanie tej metody dla kilku niezależnych
     *          sygnałów jednocześnie pomiesza ich historię!
     *
     * W prostych słowach:
     * Zapamiętuje 20 ostatnich liczb, przesuwa je w kolejce i zastępuje podaną zmienną
     * ich średnią arytmetyczną.
     */
    void runningAverage(int32_t* value){
        static int32_t avg[NUMPR];
        for (uint8_t i =0; i < (NUMPR-1); i ++)
        {
            avg[i] = avg[i+1];
        }
        avg[NUMPR-1] = *value;

        *value = 0;
        for (uint8_t i =0; i < NUMPR; i ++)
        {
            *value += avg[i];
        }
        *value /= NUMPR;
    }

};