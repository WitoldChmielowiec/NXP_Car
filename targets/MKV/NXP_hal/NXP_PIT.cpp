/**
 * @file NXP_PIT.cpp
 * @brief Implementacja sterownika timerów PIT oraz ich procedur obsługi przerwań (ISR).
 *
 * W prostych słowach:
 * Ten plik uruchamia sprzętowe timery w mikrokontrolerze MKV58F24 i obsługuje momenty,
 * w których timer doliczy do zera — kasuje flagę przerwania i odpala zapisane funkcje.
 */
#include "NXP_PIT.hpp"

/// Globalna tablica wskaźników na obiekty kanałów PIT (indeksowane 0..3), używana przez ISR.
NXP_PIT* pits[4];

extern "C" {
/**
 * @brief Procedura obsługi przerwania kanału PIT0.
 *
 * Kasuje flagę `TIF` (W1C — zapis 1 zeruje flagę) i wywołuje zarejestrowane callbacki.
 * @warning Brak sprawdzenia `pits[0] != nullptr` przed wywołaniem metody.
 */
void PIT0_IRQHandler(void) {
    PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK; // Kasowanie flagi przerwania (write-1-to-clear).
    pits[0]->runCallback();
}

/**
 * @brief Procedura obsługi przerwania kanału PIT1.
 * @warning Brak sprawdzenia `pits[1] != nullptr`.
 */
void PIT1_IRQHandler(void) {
    PIT->CHANNEL[1].TFLG = PIT_TFLG_TIF_MASK;
    pits[1]->runCallback();
}

/**
 * @brief Procedura obsługi przerwania kanału PIT2.
 * @warning Brak sprawdzenia `pits[2] != nullptr`.
 */
void PIT2_IRQHandler(void) {
    PIT->CHANNEL[2].TFLG = PIT_TFLG_TIF_MASK;
    pits[2]->runCallback();
}

/**
 * @brief Procedura obsługi przerwania kanału PIT3.
 * @warning Brak sprawdzenia `pits[3] != nullptr`.
 */
void PIT3_IRQHandler(void) {
    PIT->CHANNEL[3].TFLG = PIT_TFLG_TIF_MASK;
    pits[3]->runCallback();
}
}

/**
 * @brief Włącza zegar dla bloku PIT i zeruje rejestr `MCR` (aktywuje zegary timerów).
 *
 * W prostych słowach:
 * Włącza zasilanie zegarowe modułu PIT i zezwala wszystkim jego timerom na pracę.
 */
void NXP_PIT::enable() {
    SIM->SCGC6 |= SIM_SCGC6_PIT_MASK;       // Włączenie sygnału zegarowego dla modułu PIT.
    PIT->MCR = 0x00U;                       // Wyzerowanie bitu MDIS = uruchomienie modułu PIT.
}

/**
 * @brief Wyłącza moduł PIT poprzez ustawienie bitu `PIT_MCR_MDIS_MASK`.
 *
 * W prostych słowach:
 * Zatrzymuje działanie całego modułu timerów PIT.
 *
 * @note Oryginalny komentarz obok `PIT->MCR |= PIT_MCR_MDIS_MASK;` błędnie mówił
 * „turn on PIT” — w rzeczywistości bit `MDIS` (Module Disable) **wyłącza** moduł PIT.
 */
void NXP_PIT::disable() {
    SIM->SCGC6 |= SIM_SCGC6_PIT_MASK;       // Włączenie zegara PIT (wymagane do zapisu rejestru MCR).
    PIT->MCR |= PIT_MCR_MDIS_MASK;          // Ustawienie bitu MDIS = wyłączenie modułu PIT.
}

/**
 * @brief Konfiguruje okres odliczania kanału PIT, włącza go i rejestruje przerwanie w NVIC.
 * @return `true` po poprawnej inicjalizacji, `false` gdy brak przypisanych callbacków.
 *
 * W prostych słowach:
 * Przelicza częstotliwość na liczbę taktów zegara szyny (`BusClk / freq - 1`, bo timer
 * liczy w dół od `LDVAL` do `0` włącznie, czyli wykonuje `LDVAL + 1` cykli),
 * startuje kanał i podłącza jego przerwanie do kontrolera NVIC.
 *
 * @warning `channelEnable()` wywoływane jest przed przypisaniem `pits[channel] = this;`
 * oraz przed `NVIC_EnableIRQ(...)` (bezpiecznie tylko dopóki NVIC nie odblokuje przerwania).
 * @warning Brak ochrony przed `frequency == 0` (dzielenie przez zero) lub `frequency > BusClk` (niedomiar unsigned).
 */
bool NXP_PIT::init() {
    if (!callbackNumber) {
        return false;
    }

    enable();
    // Licznik PIT liczy od LDVAL do 0 włącznie, stąd liczba taktów na okres = LDVAL + 1.
    PIT->CHANNEL[channel].LDVAL = (CLOCK_GetFreq(kCLOCK_BusClk) / frequency) - 1;
    PIT->CHANNEL[channel].TCTRL = 0; // Reset ustawień sterowania kanałem przed startem.
    channelEnable();

    switch (channel) {
        case 0:
            NVIC_ClearPendingIRQ(PIT0_IRQn);
            NVIC_EnableIRQ(PIT0_IRQn);
            pits[0] = this;
            break;
        case 1:
            NVIC_ClearPendingIRQ(PIT1_IRQn);
            NVIC_EnableIRQ(PIT1_IRQn);
            pits[1] = this;
            break;
        case 2:
            NVIC_ClearPendingIRQ(PIT2_IRQn);
            NVIC_EnableIRQ(PIT2_IRQn);
            pits[2] = this;
            break;
        case 3:
            NVIC_ClearPendingIRQ(PIT3_IRQn);
            NVIC_EnableIRQ(PIT3_IRQn);
            pits[3] = this;
            break;
    }
    return true;
}

/**
 * @brief Wyłącza przerwanie (`TIE`) oraz samo zliczanie (`TEN`) dla danego kanału.
 *
 * W prostych słowach:
 * Wyłącza ten jeden kanał timera i blokuje jego przerwania.
 */
void NXP_PIT::channelDisable() {
    PIT->CHANNEL[channel].TCTRL &= ~PIT_TCTRL_TIE_MASK; // Wyłączenie generowania przerwania.
    PIT->CHANNEL[channel].TCTRL &= ~PIT_TCTRL_TEN_MASK; // Zatrzymanie odliczania kanału.
}

/**
 * @brief Włącza przerwanie (`TIE`) oraz uruchamia odliczanie (`TEN`) dla danego kanału.
 *
 * W prostych słowach:
 * Uruchamia wybrany kanał timera i pozwala mu zgłaszać przerwania po każdym przeładowaniu.
 */
void NXP_PIT::channelEnable() {
    PIT->CHANNEL[channel].TCTRL |= PIT_TCTRL_TIE_MASK; // Włączenie generowania przerwania.
    PIT->CHANNEL[channel].TCTRL |= PIT_TCTRL_TEN_MASK; // Uruchomienie odliczania kanału.
}

/**
 * @brief Aktualizuje częstotliwość kanału przez wpisanie nowej wartości do `LDVAL`.
 * @param frequency Nowa częstotliwość przerwań w Hz.
 *
 * W prostych słowach:
 * Przelicza nową liczbę taktów zegara dla zadanej częstotliwości i wpisuje ją do timera.
 * @note Zmiana zaczyna obowiązywać od kolejnego przeładowania licznika.
 */
void NXP_PIT::setFrequency(uint32_t frequency) {
    this->frequency = frequency;
    PIT->CHANNEL[channel].LDVAL = (CLOCK_GetFreq(kCLOCK_BusClk) / frequency) - 1;
}