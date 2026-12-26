/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of pwm driver
 *
 */

/**
 * @file NXP_pwm.cpp
 * @brief Implementacja sterownika sprzętowego PWM (moduł FTM) dla NXP MKV.
 *
 * Konfiguruje rejestry FlexTimer Module (tryb edge-aligned PWM, preskaler, wartość MOD)
 * oraz przelicza zadaną wartość wypełnienia na wartość rejestru porównania `CnV`.
 *
 * W prostych słowach:
 * To tutaj rozmawiamy bezpośrednio z rejestrami timera w mikrokontrolerze, żeby na
 * odpowiednich pinach pojawił się równy sygnał prostokątny PWM o zadanej częstotliwości.
 */
#define LOG_CHANNEL MOTOR

#include <limits>
#include <bits/algorithmfwd.h>
#include "fsl_pwm.h"
#include "NXP_pwm.hpp"
#include "logger.h"

/**
 * @brief Ustawia wypełnienie sygnału PWM dla kanału.
 *
 * @param dutyCycle Wypełnienie z zakresu `[0.0f, 1.0f]` (przycinane w razie przekroczenia).
 *
 * W prostych słowach:
 * Zamienia wartość ułamkową (np. `0.25f`) na konkretną liczbę taktów timera
 * i wpisuje ją do sprzętu.
 */
void NXP_PWM::setDutyCycle(float dutyCycle){
    dutyCycle = std::clamp(dutyCycle, 0.0f, 1.0f);
    currentValue = dutyCycle;
    setRawPeriod((uint16_t)(dutyCycle * modulo), channel);
}

/**
 * @brief Zwraca bieżącą wartość wypełnienia PWM.
 *
 * @return Ostatnio ustawiona wartość `dutyCycle` z zakresu `[0.0f, 1.0f]`.
 *
 * W prostych słowach:
 * Oddaje zapamiętaną wartość wypełnienia ustawioną wcześniej przez `setDutyCycle()`.
 */
float NXP_PWM::getDutyCycle(){
    return currentValue;
}

/**
 * @brief Inicjalizuje kanał PWM timera FTM oraz dobiera najmniejszy możliwy preskaler.
 *
 * Algorytm dzieli częstotliwość szybkiego zegara peryferiów (`kCLOCK_FastPeriphClk`) przez
 * żądaną częstotliwość PWM, a następnie szuka najmniejszego dzielnika z tablicy `dividers`,
 * dla którego wartość rejestru `MOD` mieści się w typie 16-bitowym (`< 65535`).
 *
 * @warning W bieżącej kolejności operacji rejestry `ftm->MODE`, `ftm->CONTROLS` i `ftm->SC`
 *          są zapisywane przed włączeniem bramkowania zegara (`SIM->SCGC6`). Jeśli zegar
 *          danego modułu FTM nie był wcześniej włączony (np. przez inny kanał lub kod
 *          startowy), zapis do rejestrów przed włączeniem zegara może spowodować błąd
 *          (HardFault) lub zostać zignorowany.
 *
 * W prostych słowach:
 * Ustawia pin w tryb wyjścia PWM, oblicza dzielnik zegara i wartość przepełnienia licznika
 * tak, aby timer działał z wybraną częstotliwością, po czym włącza zegar dla FTM0–FTM3
 * i na start ustawia wypełnienie na 0%.
 */
void NXP_PWM::init() {
    // Wyłączenie ochrony przed zapisem (WPDIS) i wyłączenie obsługi wejść Fault.
    ftm->MODE = (FTM_MODE_FAULTM(0x00) | FTM_MODE_WPDIS_MASK);
        // Edge-aligned PWM, stan wysoki od początku okresu (MSB=1, ELSB=1 -> High-true pulses).
        ftm->CONTROLS[channel].CnSC = FTM_CnSC_MSB_MASK | FTM_CnSC_ELSB_MASK;
        port.setMux();

    // Wybór zegara systemowego jako źródła taktowania FTM.
    ftm->SC = FTM_SC_CLKS(0x01); // System clock
    uint32_t period = CLOCK_GetFreq(kCLOCK_FastPeriphClk) / frequency;

    // Dobór najmniejszego preskalera dającego największą rozdzielczość przy 16-bitowym MOD.
    for (uint8_t i = 0; i < uint8_t(sizeof(dividers)); i++) {
        uint32_t mod = 0;
        mod = period / dividers[i];
        if (mod < std::numeric_limits<uint16_t>::max()) {
            dividerIndex = i;
            modulo = mod;
            break;
        }
    }

    // Włączenie zegara dla odpowiedniego modułu FTM (bramkowanie zegara w SIM).
    if (ftm == FTM0) {
        SIM->SCGC6 |= SIM_SCGC6_FTM0_MASK;
    } else if (ftm == FTM1) {
        SIM->SCGC6 |= SIM_SCGC6_FTM1_MASK;
    } else if (ftm == FTM2) {
        SIM->SCGC6 |= SIM_SCGC6_FTM2_MASK;
    } else if (ftm == FTM3) {
        SIM->SCGC6 |= SIM_SCGC6_FTM3_MASK;
    }
    ftm->SC |= FTM_SC_PS(dividerIndex);
    ftm->CNT = 0;
    ftm->MOD = FTM_MOD_MOD(modulo);

    setDutyCycle(0.0f);

}
