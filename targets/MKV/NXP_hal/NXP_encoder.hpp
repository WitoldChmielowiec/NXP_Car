/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_encoder.hpp
 * @brief Sterownik sprzętowego enkodera kwadraturowego na module FTM (MKV58F24).
 *
 * W prostych słowach:
 * Enkoder to „licznik obrotów” przyczepiony do koła. Gdy koło się kręci, wysyła serię
 * impulsów elektrycznych (40 impulsów na jeden pełny obrót). Ten plik każe sprzętowym
 * timerom FTM1/FTM2 zliczać te impulsy samodzielnie w tle, a co 20 milisekund (50 razy
 * na sekundę) przelicza je na wygodną prędkość obrotową w RPM.
 */

#pragma once

#include "NXP_gpio.hpp"
#include <math.h>

/**
 * @class NXP_Encoder
 * @brief Obsługuje tryb dekodera kwadraturowego (`QDCTRL`) w timerach `FTM` i przelicza impulsy na RPM.
 *
 * W prostych słowach:
 * Zamiast obciążać procesor sprawdzaniem każdego pojedynczego ząbka na tarczy koła,
 * wykorzystujemy sprzętowy licznik wewnątrz mikrokontrolera. Program tylko raz na chwilę
 * zagląda do licznika, zapisuje wynik i go zeruje.
 */
class NXP_Encoder{
public:
    /**
     * @enum Mode
     * @brief Tryb pracy dekodera kwadraturowego FTM.
     */
    enum class Mode {
        SingleCounter, ///< Tryb liczenia zboczy + kierunek (`QUADMODE = 1`, używany w `Kitty`).
        Normal         ///< Pełne dekodowanie faz A/B (`QUADMODE = 0`).
    };
private:
    FTM_Type* ftm;                ///< Wskaźnik do sprzętowego modułu timera (w bolidzie `FTM1` i `FTM2`).
    NXP_PORT& pinA;               ///< Konfiguracja pinu kanału A enkodera.
    NXP_PORT& pinB;               ///< Konfiguracja pinu kanału B enkodera.
    Mode mode;                    ///< Wybrany tryb zliczania impulsów.
    int16_t lastTicksValue = 0;   ///< Liczba impulsów odczytana w ostatnim oknie pomiarowym (ze znakiem kierunku).
    uint16_t ticksPerRevolution = 0; ///< Liczba impulsów przypadająca na 1 pełny obrót koła (40 w `Kitty`).
    uint16_t lastRPMValue = 0;    ///< Ostatnio wyliczona prędkość obrotowa koła [RPM] (wartość bezwzględna).
public:
    /**
     * @brief Konstruktor sterownika enkodera.
     * @param ftm Moduł `FTM` obsługujący enkoder.
     * @param pinA Pin sygnału A.
     * @param pinB Pin sygnału B.
     * @param mode Tryb pracy dekodera.
     * @param ticksPerRevolution Liczba impulsów na pełny obrót.
     *
     * W prostych słowach:
     * Zapamiętuje, do którego timera i których pinów podłączony jest czujnik obrotów
     * oraz ile „tyknięć” daje jeden obrót koła.
     */
    NXP_Encoder(FTM_Type* ftm, NXP_PORT& pinA, NXP_PORT& pinB, Mode mode, uint16_t ticksPerRevolution) : ftm(ftm), pinA(pinA), pinB(pinB), mode(mode), ticksPerRevolution(ticksPerRevolution) { }

    /**
     * @brief Konfiguruje piny, włącza zegar FTM oraz aktywuje sprzętowy dekoder kwadraturowy.
     *
     * W prostych słowach:
     * Ustawia piny, „podłącza prąd” do wybranego timera i przełącza go w tryb zliczania
     * impulsów z zewnątrz zamiast zwykłego odliczania czasu.
     */
    void init() {
        pinA.setMux();
        pinB.setMux();

        if (ftm == FTM0) {
            SIM->SCGC6 |= SIM_SCGC6_FTM0_MASK;
        } else if (ftm == FTM1) {
            SIM->SCGC6 |= SIM_SCGC6_FTM1_MASK;
        } else if (ftm == FTM2) {
            SIM->SCGC6 |= SIM_SCGC6_FTM2_MASK;
        } else if (ftm == FTM3) {
            SIM->SCGC6 |= SIM_SCGC6_FTM3_MASK;
        }

        // Pełny 16-bitowy zakres licznika 0..65535.
        ftm->MOD = 0xFFFF;
        ftm->CNTIN = 0;

        // Wyłączenie ochrony zapisu i włączenie zaawansowanych funkcji FTM.
        ftm->MODE |= FTM_MODE_WPDIS_MASK;
        ftm->MODE |= FTM_MODE_FTMEN_MASK;

        // Włączenie trybu kwadraturowego.
        ftm->QDCTRL &= ~FTM_QDCTRL_QUADMODE_MASK;
        ftm->QDCTRL |= FTM_QDCTRL_QUADEN_MASK;

        if (mode == Mode::SingleCounter) {
            ftm->QDCTRL |= FTM_QDCTRL_QUADMODE_MASK;
        }
        // Źródło taktowania 3 = zewnętrzny zegar / dekoder kwadraturowy.
        ftm->SC |= FTM_SC_CLKS(3);
    }

    /** @brief Zwraca wartość bezwzględną impulsów z ostatniego okna pomiarowego (20 ms). */
    uint16_t getTicks() {
        return abs(lastTicksValue);
    }

    /** @brief Zwraca ostatnio obliczoną prędkość obrotową koła [RPM]. */
    uint16_t getRPM() {
        return lastRPMValue;
    }

    /**
     * @brief Odczytuje bieżący stan sprzętowego licznika `FTM->CNT` i natychmiast go zeruje.
     *
     * W prostych słowach:
     * Spisuje, ile „ząbków” koło zrobiło od poprzedniego sprawdzenia, i nastawia licznik
     * z powrotem na zero na kolejne 20 milisekund.
     */
    void updateTicks() {
        lastTicksValue = static_cast<int16_t>(ftm->CNT);
        ftm->CNT = 0;
    }

    /**
     * @brief Przelicza ostatnią liczbę impulsów na obroty na minutę (RPM).
     *
     * @note Wzór zakłada na sztywno wywołanie z częstotliwością `50 Hz` (`PIT2` co 20 ms):
     *       `RPM = (|ticks| / ticksPerRevolution) * 50 [pomiarów/s] * 60 [s/min]`.
     *
     * W prostych słowach:
     * Zamienia „ile impulsów zliczyliśmy w 1/50 sekundy” na zrozumiałą jednostkę RPM
     * (obroty na minutę).
     */
    void updateRPM() {
        lastRPMValue = (float) ((float)abs(lastTicksValue) / (float)ticksPerRevolution) * 50.0f * 60.0f;
    }

    /**
     * @brief Statyczna funkcja przerwania (ISR) dla timera `PIT2` (50 Hz).
     * @param arg Wskaźnik na instancję `NXP_Encoder` rzutowany przez `uint32_t*`.
     *
     * W prostych słowach:
     * Co 20 ms timer `PIT2` woła tę funkcję kolejno dla prawego i lewego koła, aby
     * uaktualnić aktualną prędkość jazdy.
     */
    static void ISR(uint32_t* arg) {
        auto encoder = (NXP_Encoder*) arg;
        encoder->updateTicks();
        encoder->updateRPM();
    }
};