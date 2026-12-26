/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_DMA.cpp
 * @brief Implementacja sterownika kontrolera DMA0 oraz wektorów przerwań dla MKV58F24.
 *
 * Zawiera obsługę rejestrów `SIM`, `DMAMUX0`, `DMA0->TCD`, tablicę wskaźników na obiekty
 * kanałów oraz 16 współdzielonych procedur obsługi przerwań (ISR) dla kanałów 0–31.
 *
 * W prostych słowach:
 * To jest „silnik” mechanizmu DMA. Konfiguruje sprzętowe rejestry procesora, żeby
 * potrafiły samodzielnie przenosić bajty danych w tle, a po zakończeniu każdej paczki
 * wywołuje przypisaną funkcję w programie autka.
 */

#include "MKV58F24_features.h"
#include "NXP_DMA.h"

/// Globalna tablica wskaźników na obiekty sterowników DMA (indeksowana numerem kanału 0..31).
NXP_DMA* dmaHandlers[32];

/// Mapa numerów przerwań NVIC — każdy wektor obsługuje parę kanałów: `(N, N + 16)`.
static const IRQn_Type DMA_IRQn[] = {DMA0_DMA16_IRQn, DMA1_DMA17_IRQn, DMA2_DMA18_IRQn, DMA3_DMA19_IRQn, DMA4_DMA20_IRQn, DMA5_DMA21_IRQn, DMA6_DMA22_IRQn, DMA7_DMA23_IRQn, DMA8_DMA24_IRQn, DMA9_DMA25_IRQn, DMA10_DMA26_IRQn, DMA11_DMA27_IRQn, DMA12_DMA28_IRQn, DMA13_DMA29_IRQn, DMA14_DMA30_IRQn, DMA15_DMA31_IRQn};

/**
 * @brief Przydziela kanał DMA na podstawie źródła żądania i rejestruje obiekt w tablicy ISR.
 * @param source Źródło żądania sprzętowego DMA (`dma_request_source_t`).
 *
 * W prostych słowach:
 * Prosi system o numer wolnego kanału DMA dla wybranego urządzenia. Jeśli kanał istnieje,
 * zapisuje ten obiekt w globalnej tablicy, aby przerwanie wiedziało, do kogo się odezwać.
 *
 * @warning Nie sprawdza górnego zakresu `channel` (zakłada, że `getDMAChannel` zwraca wartość `< 32` lub `-1`).
 */
NXP_DMA::NXP_DMA(dma_request_source_t source) {
    channel = getDMAChannel(source);
    if (channel == -1) return; // Brak wolnego lub obsługiwanego kanału DMA.
    dmaHandlers[channel] = this;
    this->source = source;
    initialised = true;
}

/**
 * @brief Inicjalizuje zegary DMA/DMAMUX, kieruje źródło na kanał i włącza przerwanie NVIC.
 * @param callbackHandler_m Wskaźnik na funkcję zwrotną wywoływaną po zakończeniu transferu.
 * @param args_m Argumenty przekazywane do funkcji zwrotnej.
 *
 * W prostych słowach:
 * Włącza zasilanie zegarem dla bloków DMAMUX i DMA, podpina konkretne źródło sygnału
 * do wybranego kanału oraz aktywuje obsługę jego przerwania w kontrolerze NVIC.
 */
void NXP_DMA::init(void (*callbackHandler_m)(uint32_t* args), uint32_t* args_m) {
    if (!initialised) return;

    this->args = args_m;
    this->callbackHandler = callbackHandler_m;

    // Włączenie sygnałów zegarowych dla multipleksera DMAMUX0 oraz kontrolera DMA0.
    SIM->SCGC6 |= SIM_SCGC6_DMAMUX_MASK;
    SIM->SCGC7 |= SIM_SCGC7_DMA_MASK;

    // Przed zmianą źródła należy wyzerować kanał DMAMUX, potem włączyć go z nowym źródłem.
    DMAMUX0->CHCFG[channel] = 0;
    DMAMUX0->CHCFG[channel] = DMAMUX_CHCFG_ENBL_MASK | DMAMUX_CHCFG_SOURCE(source);

    // Kanały 0..15 oraz 16..31 współdzielą te same wektory przerwań w NVIC (N z N+16).
    if (channel <= 15) {
        NVIC_ClearPendingIRQ(DMA_IRQn[channel]);
        NVIC_EnableIRQ(DMA_IRQn[channel]);
    } else if (channel <= 31) {
        NVIC_ClearPendingIRQ(DMA_IRQn[channel - 16]);
        NVIC_EnableIRQ(DMA_IRQn[channel - 16]);
    }
}

/**
 * @brief Wspólna procedura rozdzielająca przerwanie dla pary kanałów DMA (`cal1`, `cal2`).
 * @param cal1 Numer niższego kanału w parze (0..15).
 * @param cal2 Numer wyższego kanału w parze (16..31, równy `cal1 + 16`).
 *
 * W prostych słowach:
 * Dwa kanały DMA dzielą ten sam „dzwonek” przerwania. Ta funkcja sprawdza w rejestrze `INT`,
 * który z nich właśnie skończył kopiowanie, kasuje jego flagę i uruchamia jego funkcję zwrotną.
 *
 * @warning **Znany błąd:** w gałęzi `else if` dla kanału `cal2` przekazywane jest
 * `dmaHandlers[cal1]->args` zamiast `dmaHandlers[cal2]->args`!
 * @warning Brak sprawdzenia, czy `dmaHandlers[...]` oraz `callbackHandler` nie są `nullptr`.
 * @note Rejestr `DMA0->INT` jest typu W1C (zapis `1` kasuje flagę). Użycie operatora `|=`
 * może przypadkowo skasować flagi innych oczekujących kanałów — bezpieczniejsze byłoby `=`.
 */
void callback(uint8_t cal1, uint8_t cal2) {
    if (DMA0->INT & (1u << cal1)) {
        DMA0->INT |= (1u << cal1); // Skasuj flagę przerwania dla kanału cal1 (W1C).
        dmaHandlers[cal1]->callbackHandler(dmaHandlers[cal1]->args);
    } else if (DMA0->INT & (1u << cal2)) {
        DMA0->INT |= (1u << cal2); // Skasuj flagę przerwania dla kanału cal2 (W1C).
        // UWAGA (błąd w istniejącym kodzie): przekazano argumenty z cal1 zamiast cal2!
        dmaHandlers[cal2]->callbackHandler(dmaHandlers[cal1]->args);
    }
}

/**
 * @brief Ustawia bit kanału w rejestrze żądań `DMA0->ERQ`, uruchamiając odbiór wyzwoleń.
 *
 * W prostych słowach:
 * Pozwala urządzeniu peryferyjnemu (np. UART) faktycznie uruchamiać transfery na tym kanale.
 */
void NXP_DMA::enableRequest() {
    if (initialised) {
        DMA0->ERQ |= (1u << channel);
    }
}

/**
 * @brief Konfiguruje pola deskryptora transferu (TCD) dla domyślnego przesyłu bajt po bajcie.
 *
 * W prostych słowach:
 * Ustawia reguły przesyłania: źródło przesuwa się co 1 bajt (`SOFF = 1`), cel stoi
 * w miejscu (`DOFF = 0`, typowe np. dla rejestru UART), każda paczka ma 1 bajt (`NBYTES = 1`),
 * a po wysłaniu całości kanał zgłasza przerwanie i sam się wyłącza (`INTMAJOR | DREQ`).
 *
 * @note Ustawienie bitu `DMA_CSR_START_MASK` wyzwala pojedyncze żądanie startowe natychmiast
 * po zapisie rejestru `CSR`.
 */
void NXP_DMA::setInitialValues() {
    if (!initialised) return;
    DMA0->TCD[channel].SOFF = 1;            // Inkrementacja adresu źródłowego o 1 bajt po każdym transferze.
    DMA0->TCD[channel].NBYTES_MLNO = 1;     // Liczba bajtów w jednej pętli podrzędnej (minor loop).
    DMA0->TCD[channel].DOFF = 0;            // Stały adres docelowy (np. rejestr danych peryferium).
    DMA0->TCD[channel].ATTR =  0;           // Rozmiar źródła i celu = 8 bitów (1 bajt), bez modulo.
    DMA0->TCD[channel].SLAST = 0;           // Brak korekty adresu źródłowego po zakończeniu pętli głównej.
    DMA0->TCD[channel].DLAST_SGA = 0;       // Brak korekty adresu docelowego / brak scatter-gather.
    // INTMAJOR: przerwanie po zakończeniu całości; DREQ: wyłącz żądania ERQ po zakończeniu; START: start transferu.
    DMA0->TCD[channel].CSR = DMA_CSR_INTMAJOR_MASK | DMA_CSR_DREQ_MASK | DMA_CSR_START_MASK;
}

/**
 * @brief Zapisuje adres docelowy w deskryptorze TCD kanału (`DADDR`).
 * @param address Docelowy adres 32-bitowy.
 *
 * W prostych słowach:
 * Mówi kontrolerowi DMA, pod jaki adres w pamięci lub peryferium ma zapisywać bajty.
 */
void NXP_DMA::setDestinationAddress(uint32_t address) {
    if (!initialised) return;
    DMA0->TCD[channel].DADDR = address;
}

/**
 * @brief Zapisuje adres źródłowy oraz liczbę iteracji pętli głównej (`SADDR`, `BITER`, `CITER`).
 * @param address Adres początku bufora z danymi do wysłania.
 * @param bytesCount Całkowita liczba bajtów do przesłania.
 *
 * W prostych słowach:
 * Wskazuje, skąd pobrać dane i ustawia oba liczniki (początkowy `BITER` i bieżący `CITER`)
 * na liczbę bajtów do wysłania.
 */
void NXP_DMA::setSourceAddress(uint32_t address, uint32_t bytesCount) {
    if (!initialised) return;
    DMA0->TCD[channel].SADDR = address;
    DMA0->TCD[channel].BITER_ELINKNO = bytesCount; // Wartość początkowa licznika głównego.
    DMA0->TCD[channel].CITER_ELINKNO = bytesCount; // Bieżąca liczba pozostałych iteracji.
}

/**
 * @brief Tworzy i zwraca współdzieloną atrapę obiektu `NXP_DMA` ze źródłem 0.
 * @return Referencja do statycznego obiektu pustego DMA.
 *
 * W prostych słowach:
 * Zwraca pusty obiekt „zastępczy”, gdy chcemy przekazać referencję do DMA, ale nie używamy go.
 */
NXP_DMA& NXP_DMA::emptyDMA(){
    static NXP_DMA emptyDMA = {(dma_request_source_t)0 };
    return emptyDMA;
}


extern "C" {
/** @name Procedury obsługi przerwań (ISR) współdzielonych par kanałów DMA0..DMA31
 * @{
 */
void DMA0_DMA16_IRQHandler(void) { callback(0, 16); }
void DMA1_DMA17_IRQHandler(void) { callback(1, 17); }
void DMA2_DMA18_IRQHandler(void) { callback(2, 18); }
void DMA3_DMA19_IRQHandler(void) { callback(3, 19); }
void DMA4_DMA20_IRQHandler(void) { callback(4, 20); }
void DMA5_DMA21_IRQHandler(void) { callback(5, 21); }
void DMA6_DMA22_IRQHandler(void) { callback(6, 22); }
void DMA7_DMA23_IRQHandler(void) { callback(7, 23); }
void DMA8_DMA24_IRQHandler(void) { callback(8, 24); }
void DMA9_DMA25_IRQHandler(void) { callback(9, 25); }
void DMA10_DMA26_IRQHandler(void) { callback(10, 26); }
void DMA11_DMA27_IRQHandler(void) { callback(11, 27); }
void DMA12_DMA28_IRQHandler(void) { callback(12, 28); }
void DMA13_DMA29_IRQHandler(void) { callback(13, 29); }
void DMA14_DMA30_IRQHandler(void) { callback(14, 30); }
void DMA15_DMA31_IRQHandler(void) { callback(15, 31); }
/** @} */

/**
 * @brief Procedura obsługi przerwania błędu kontrolera DMA.
 *
 * W prostych słowach:
 * Wywoływana, gdy podczas transferu DMA wystąpi błąd sprzętowy. Obecnie nie wykonuje żadnej akcji.
 * @note Pusta implementacja — błędy transferu DMA nie są obsługiwane ani logowane.
 */
void DMA_Error_IRQHandler(void) {

}
}
