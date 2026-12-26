/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_adc.cpp
 * @brief Implementacja sterownika przetwornika analogowo-cyfrowego HSADC0/HSADC1.
 *
 * W prostych słowach:
 * Zawiera kod konfigurujący sprzętowy przetwornik ADC w MKV58F24 oraz funkcje przerwań,
 * które po zakończeniu serii 8 pomiarów kopiują wyniki i wołają sterownik kamery.
 */

#include "fsl_hsadc.h"
#include "NXP_adc.hpp"

/// Tablica wskaźników na obiekty obsługujące moduły sprzętowe `HSADC0` ([0]) i `HSADC1` ([1]).
NXP_ADC* HSADCInstances[2];

/**
 * @brief Rejestruje callbacki dla konwerterów A/B oraz zapisuje instancję w `HSADCInstances`.
 * @param baseAdc Wskaźnik na moduł sprzętowy (`HSADC0` lub `HSADC1`).
 * @param converterAHandler Funkcja zwrotna wywoływana po skanie konwertera A.
 * @param converterBHandler Funkcja zwrotna wywoływana po skanie konwertera B.
 *
 * W prostych słowach:
 * Podłącza funkcje odbierające gotowe dane z konwertera A i B oraz zapamiętuje ten obiekt,
 * aby globalne przerwania wiedziały, gdzie zapisać wyniki.
 */
NXP_ADC::NXP_ADC(HSADC_Type* baseAdc, void (*converterAHandler)(uint8_t), void (*converterBHandler)(uint8_t)) : baseAdc(baseAdc) {
        A.converterHandler = converterAHandler;
        B.converterHandler = converterBHandler;

        if (baseAdc == HSADC0) {
            HSADCInstances[0] = this;
        } else if (baseAdc == HSADC1) {
            HSADCInstances[1] = this;
        }
}

/**
 * @brief Konfiguruje moduł HSADC, sloty próbek (0..7 dla A, 8..15 dla B), zegary i przerwania.
 *
 * W prostych słowach:
 * Ustawia przetwornik w tryb niezależny (niejednoczesny), przypisuje wszystkie dodane
 * próbki do sprzętowych slotów, włącza zegar dla wybranego modułu i odblokowuje przerwanie
 * końca skanu w kontrolerze NVIC.
 *
 * @warning Łańcuch `if / else if / else if / else if` uruchamia tylko **jeden** konwerter
 * (A ma priorytet nad B) — nawet jeśli próbki dodano do obu części naraz.
 * @note Funkcja `HSADC_ClearStatusFlags` czyści tu wyłącznie flagi konwertera B, także wtedy,
 * gdy używany jest konwerter A.
 */
void NXP_ADC::init() {
    hsadc_config_t  hsadcConfig;
    HSADC_GetDefaultConfig(&hsadcConfig);
    hsadcConfig.enableSimultaneousMode = false; // Konwertery A i B pracują niezależnie.
    HSADC_Init(baseAdc, &hsadcConfig);

    // Konwerter A zajmuje sloty 0..7, konwerter B sloty 8..15.
    for (uint8_t i = 0; i < A.samplesCount; i++) {
        A.samples.at(i)->init(baseAdc, i);
    }

    for (uint8_t i = 0; i < B.samplesCount; i++) {
        B.samples.at(i)->init(baseAdc, i + 8);
    }

    // Wyczyszczenie flag końca skanu / kalibracji konwertera B oraz włączenie IRQ wyniku próbki nr 15.
    HSADC_ClearStatusFlags(baseAdc,  kHSADC_ConverterBEndOfScanFlag | kHSADC_ConverterBEndOfCalibrationFlag);
    HSADC_EnableSampleResultReadyInterrupts(baseAdc, HSADC_SAMPLE_MASK(sampleMask), true);

    if (baseAdc == HSADC0 && A.samplesCount > 0) {
        SIM->SCGC5 |= SIM_SCGC5_HSADC0_MASK; // Zegar dla HSADC0.
        A.init(baseAdc);
        NVIC_ClearPendingIRQ(HSADC0_CCA_IRQn);
        NVIC_EnableIRQ(HSADC0_CCA_IRQn);
        HSADC_EnableInterrupts(baseAdc, kHSADC_ConverterAEndOfScanInterruptEnable);
    } else if (baseAdc == HSADC0 && B.samplesCount > 0) {
        SIM->SCGC5 |= SIM_SCGC5_HSADC0_MASK; // Zegar dla HSADC0.
        B.init(baseAdc);
        NVIC_ClearPendingIRQ(HSADC0_CCB_IRQn);
        NVIC_EnableIRQ(HSADC0_CCB_IRQn);
        HSADC_EnableInterrupts(baseAdc, kHSADC_ConverterBEndOfScanInterruptEnable);
    } else if (baseAdc == HSADC1 && A.samplesCount > 0) {
        SIM->SCGC2 |= SIM_SCGC2_HSADC1_MASK; // Zegar dla HSADC1 (inny rejestr SCGC2).
        A.init(baseAdc);
        NVIC_ClearPendingIRQ(HSADC1_CCA_IRQn);
        NVIC_EnableIRQ(HSADC1_CCA_IRQn);
        HSADC_EnableInterrupts(baseAdc, kHSADC_ConverterAEndOfScanInterruptEnable);
    } else if (baseAdc == HSADC1 && B.samplesCount > 0) {
        SIM->SCGC2 |= SIM_SCGC2_HSADC1_MASK; // Zegar dla HSADC1.
        B.init(baseAdc);
        NVIC_ClearPendingIRQ(HSADC1_CCB_IRQn);
        NVIC_EnableIRQ(HSADC1_CCB_IRQn);
        HSADC_EnableInterrupts(baseAdc, kHSADC_ConverterBEndOfScanInterruptEnable);
    }
}

/**
 * @brief Konfiguruje, zasila i czeka na wybudzenie wybranego podprzetwornika (A lub B).
 * @param baseAdc Wskaźnik na rejestr bazowy modułu HSADC.
 *
 * W prostych słowach:
 * Włącza zasilanie analogowej części przetwornika i aktywnie czeka w pętli, aż zniknie
 * flaga uśpienia (`PowerDown`), co oznacza gotowość do pomiarów.
 */
void NXP_ADC::Converter::init(HSADC_Type* baseAdc)  {
    hsadc_converter_config_t  converterConfig;
    HSADC_GetDefaultConverterConfig(&converterConfig);
    HSADC_SetConverterConfig(baseAdc, (_hsadc_converter_id)type , &converterConfig);

    HSADC_EnableConverterPower(baseAdc, (_hsadc_converter_id)type, true);
    if (type == Converter::Type::A) {
        while ((kHSADC_ConverterAPowerDownFlag) == ((kHSADC_ConverterAPowerDownFlag) & HSADC_GetStatusFlags(baseAdc))) { ; }
    } else if (type == Converter::Type::B) {
        while ((kHSADC_ConverterBPowerDownFlag) == ((kHSADC_ConverterBPowerDownFlag) & HSADC_GetStatusFlags(baseAdc))) { ; }
    }
}

/**
 * @brief Dopisuje próbkę do tablicy 8 slotów podprzetwornika.
 * @param sample Wskaźnik na konfigurowaną próbkę.
 * @return `true` jeśli miejsce było dostępne, `false` gdy tablica jest już pełna (8 próbek).
 *
 * W prostych słowach:
 * Wrzuca kolejny pomiar na listę do wykonania (maksymalnie 8 na jedną połówkę ADC).
 */
bool NXP_ADC::Converter::appendSample(Sample *sample) {
    if (samplesCount < samples.size()) {
        samples.at(samplesCount) = sample;
        samplesCount++;
        return true;
    }
    return false;
}

/**
 * @brief Kieruje próbkę do podprzetwornika A lub B na podstawie jej pola `converterType`.
 * @param sample Wskaźnik na próbkę.
 * @return `true` dla typu A lub B, `false` w przeciwnym razie.
 *
 * W prostych słowach:
 * Automatycznie wrzuca pomiar do właściwej listy (A lub B).
 *
 * @warning Funkcja ignoruje wartość zwracaną przez `A.appendSample`/`B.appendSample`
 * i zwraca `true` nawet wtedy, gdy limit 8 próbek został już przekroczony.
 */
bool NXP_ADC::appendSample(Sample *sample) {
    if (sample->converterType == Converter::Type::A) {
        A.appendSample(sample);
        return true;
    } else if (sample->converterType == Converter::Type::B) {
        B.appendSample(sample);
        return true;
    }
    return false;
}

/**
 * @brief Kopiuje 8 wyników pomiarów z rejestrów HSADC do bufora RAM i wywołuje callback.
 * @param converterType Który podprzetwornik zakończył skan (A: sloty 0..7, B: sloty 8..15).
 *
 * W prostych słowach:
 * Odbiera 8 świeżo zmierzonych wartości z przetwornika i od razu daje znać np. kamerze,
 * że może je uśrednić.
 *
 * @warning Brak sprawdzenia, czy `converterHandler != nullptr` przed wywołaniem.
 */
void NXP_ADC::saveData(Converter::Type converterType) {
    if (converterType == Converter::Type::A) {
        for(uint8_t i = 0; i < 8; i ++) {
            A.conversionValues[i] = HSADC_GetSampleResultValue(baseAdc, i);
        }
        A.converterHandler(0);
    } else if (converterType == Converter::Type::B) {
        for(uint8_t i = 0; i < 8; i ++) {
            B.conversionValues[i] = HSADC_GetSampleResultValue(baseAdc, i + 8);
        }
        B.converterHandler(0);
    }
}

/**
 * @brief Zwraca wskaźnik na 8-elementowy bufor wyników wskazanego podprzetwornika.
 * @param converterType Konwerter A lub B.
 * @return Wskaźnik na `conversionValues` lub `nullptr` dla nieznanego typu.
 *
 * W prostych słowach:
 * Daje dostęp do tablicy z ostatnimi 8 surowymi wynikami pomiaru.
 */
uint16_t* NXP_ADC::getBufferValues(Converter::Type converterType){
    if (converterType == Converter::Type::A) {
        return A.conversionValues;
    } else if (converterType == Converter::Type::B) {
        return B.conversionValues;
    }
    return {};
}

/**
 * @brief Wyzwala programowo pojedynczą sekwencję konwersji (skan) na aktywnym konwerterze.
 *
 * W prostych słowach:
 * Każe przetwornikowi natychmiast wykonać całą serię dodanych pomiarów (priorytet ma A).
 */
void  NXP_ADC::startConversion() {
    if (A.samplesCount > 0) {
        HSADC_DoSoftwareTriggerConverter(baseAdc, kHSADC_ConverterA);
    } else if (B.samplesCount > 0) {
        HSADC_DoSoftwareTriggerConverter(baseAdc, kHSADC_ConverterB);
    }
}

extern "C" {
/**
 * @brief Przerwanie błędu modułu HSADC (czyści flagę `EOCALIA` w `HSADC0`).
 * @note Dotyczy wyłącznie `HSADC0`, bez obsługi ewentualnych błędów `HSADC1`.
 */
void HSADC_ERR_IRQHandler() {
    HSADC0->STAT |= HSADC_STAT_EOCALIA_MASK;
}

/**
 * @brief Przerwanie końca skanu konwertera A modułu HSADC0.
 * @warning **Znany błąd:** czyści flagę `HSADC_STAT_EOSIB_MASK` (konwerter **B**)
 * zamiast `HSADC_STAT_EOSIA_MASK` (konwerter **A**)!
 */
void HSADC0_CCA_IRQHandler() {
    HSADC0->STAT |= HSADC_STAT_EOSIB_MASK; // UWAGA (błąd): kasuje flagę konwertera B zamiast A!
    HSADCInstances[0]->saveData(NXP_ADC::Converter::Type::A);
}

/**
 * @brief Przerwanie końca skanu konwertera B modułu HSADC0.
 * @note Użycie `|=` na rejestrze statusu W1C może przypadkowo wyczyścić inne aktywne flagi.
 */
void HSADC0_CCB_IRQHandler() {
    HSADC0->STAT |= HSADC_STAT_EOSIB_MASK;
    HSADCInstances[0]->saveData(NXP_ADC::Converter::Type::B);
}

/**
 * @brief Przerwanie końca skanu konwertera A modułu HSADC1.
 * @warning **Znany błąd:** czyści flagę `EOSIB` w module **`HSADC0`** zamiast `EOSIA` w **`HSADC1`**!
 */
void HSADC1_CCA_IRQHandler() {
    HSADC0->STAT |= HSADC_STAT_EOSIB_MASK; // UWAGA (błąd): błędny moduł (HSADC0) i błędna flaga (B zamiast A)!
    HSADCInstances[1]->saveData(NXP_ADC::Converter::Type::A);
}

/**
 * @brief Przerwanie końca skanu konwertera B modułu HSADC1.
 * @warning **Znany błąd:** czyści flagę `EOSIB` w module **`HSADC0`** zamiast w **`HSADC1`**!
 */
void HSADC1_CCB_IRQHandler() {
    HSADC0->STAT |= HSADC_STAT_EOSIB_MASK; // UWAGA (błąd): błędny moduł (HSADC0 zamiast HSADC1)!
    HSADCInstances[1]->saveData(NXP_ADC::Converter::Type::B);
}
}

/**
 * @brief Konfiguruje pin analogowy (jednorazowo) oraz sprzętowy slot próbki w HSADC.
 * @param baseAdc Wskaźnik na rejestr bazowy `HSADC0` lub `HSADC1`.
 * @param indexInRegisterSample Indeks slotu próbki (0..15).
 *
 * W prostych słowach:
 * Przy pierwszym wywołaniu przełącza nóżkę procesora w tryb analogowy, a następnie zapisuje
 * w rejestrze HSADC, który kanał ma być mierzony w danym kroku skanowania.
 *
 * @warning **Drobny błąd/dziwactwo:** maska `& 0xFFu` przy ustawianiu `channel67MuxNumber`
 * powinna wynosić `0x0Fu`, aby wyodrębnić wyłącznie młodsze 4 bity podmultipleksera.
 */
void NXP_ADC::Sample::init(HSADC_Type* baseAdc, uint8_t indexInRegisterSample) {
    if (!initialised) {
        pinMux.setMux();
        initialised = true;
    }

    hsadc_sample_config_t sampleConfig;
    HSADC_GetDefaultSampleConfig(&sampleConfig);
    HSADC_EnableConverter(baseAdc, (_hsadc_converter_id)converterType, true);

    // Starsze 4 bity = numer kanału, młodsze 4 bity = wybór wejścia na MUX67.
    sampleConfig.channelNumber = static_cast<uint8_t>(channel) >> 4u;
    sampleConfig.channel67MuxNumber = static_cast<uint8_t>(channel) & 0xFFu; // UWAGA: powinno być 0x0Fu (nie 0xFFu).

    HSADC_SetSampleConfig(baseAdc, indexInRegisterSample, &sampleConfig);
    HSADC_EnableSample(baseAdc, HSADC_SAMPLE_MASK(indexInRegisterSample), true);
}