/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of uart
 *
 */

/**
 * @file NXP_uart.cpp
 * @brief Implementacja sterownika UART dla mikrokontrolera NXP MKV (przerwania + FIFO + DMA TX).
 *
 * Zawiera konfigurację rejestrów UART (obliczanie dzielnika prędkości SBR z zaokrągleniem,
 * włączenie FIFO sprzętowego, konfigurację przerwań NVIC), obsługę buforów kołowych
 * oraz współpracę między przerwaniami `TDRE` i transferami DMA.
 *
 * W prostych słowach:
 * To tutaj dzieje się cała „poczta” autka: jak szybko mają lecieć bity przez kabel,
 * jak buforować znaki w przerwańkach oraz jak płynnie przekazywać pałeczkę między
 * zwykłym wysyłaniem a szybkim DMA.
 */

#include "HALina.hpp"
#include "NXP_uart.hpp"
#include "fsl_clock.h"

using namespace halina;

/// Bufor pomocniczy używany przy wstępnej konfiguracji źródła DMA (długość transferu = 0).
uint8_t dmaInitBuffer[] = {'A', 'B', 'C', 'D', 'E'};
/// Globalna tablica wskaźników mapująca numery peryferiów UART0..UART5 na obiekty `NXP_Uart` dla przerwań C.
NXP_Uart* nxpUartHandlers[6];

/**
 * @brief Kolejkuje blok danych do wysłania przez DMA i uruchamia transfer, jeśli tor jest wolny.
 *
 * @param dataPointer Wskaźnik na bufor danych do wysłania.
 * @param dataSize    Liczba bajtów do przesłania.
 *
 * @note Transfer startuje od razu tylko wtedy, gdy `DMAworking == false` i `txRingBuffer` jest pusty.
 *       W przeciwnym razie zostanie uruchomiony później z poziomu `UART_IRQ()`.
 *
 * W prostych słowach:
 * Dopisuje dużą paczkę danych do kolejki DMA. Jeśli właśnie nic innego się nie wysyła,
 * natychmiast odpala wysyłanie.
 */
void NXP_Uart::appendDMA(uint8_t* dataPointer, uint32_t dataSize) {
    if (DMAenable) {
        dmaData.append(DMAData<uint8_t>(dataPointer, dataSize));
        // Nie uruchamiamy DMA, jeśli trwa już inny transfer DMA lub czekają dane w txRingBuffer.
        if (!DMAworking && RingBuffer_IsEmpty(&txRingBuffer)) {
            sendDma();
        }
    }
}

/**
 * @brief Callback kończący transfer DMA i oddający sterowanie przerwaniu `TX_EMPTY`.
 *
 * @param args Wskaźnik na obiekt `NXP_Uart` przekazany podczas `initDMA()`.
 *
 * W prostych słowach:
 * Gdy DMA skończy wysyłanie paczki, wyłącza bit żądań DMA w UART-cie i budzi przerwanie
 * `TX_EMPTY` — ono sprawdzi, czy trzeba wysłać coś jeszcze z bufora kołowego lub kolejki DMA.
 */
void NXP_Uart::DMAcallback(uint32_t* args) {
    auto handler = (NXP_Uart*)args;
    handler->DMAworking = false;
    handler->uart->C5 &= ~ UART_C5_TDMAS_MASK; // Wyłączenie generowania żądań DMA przez UART.
    handler->enableInterrupt(InterruptType::TX_EMPTY); // Przekazanie obsługi z powrotem do przerwania CPU.
}

/**
 * @brief Przekazuje nadajnik UART pod kontrolę DMA i startuje wysyłanie kolejnej paczki z `dmaData`.
 *
 * @return `true`, gdy transfer DMA został zainicjowany; `false`, gdy `DMAenable == false`.
 *
 * @note Aby UART faktycznie generował żądania DMA przy pustym buforze nadawczym,
 *       konieczne jest jednoczesne ustawienie obu bitów: `UART_C5_TDMAS_MASK` oraz `UART_C2_TIE_MASK`.
 *
 * W prostych słowach:
 * Pobiera następną paczkę z kolejki DMA, ustawia jej adres i rozmiar w kontrolerze DMA
 * i każe sprzętowi UART prosić DMA o kolejne bajty zamiast zawracać głowę procesorowi.
 */
bool NXP_Uart::sendDma() {
    if (DMAenable) {
        DMAworking = true;
        uart->C5 |= UART_C5_TDMAS_MASK; // Przekierowanie żądania TX empty z CPU IRQ na DMA.
        enableInterrupt(InterruptType::TX_EMPTY); // Wymagane razem z TDMAS do wyzwalania DMA.
        DMAData lastData = dmaData.get();
        dmaTX.setSourceAddress((uint32_t)lastData.dataPointer, lastData.dataSize);
        dmaTX.enableRequest();
        return true;
    }
    return false;
}

/**
 * @brief Inicjalizuje kanał DMA przypisany do nadajnika tego portu UART.
 *
 * Jako adres docelowy ustawia rejestr danych `uart->D`.
 *
 * W prostych słowach:
 * Konfiguruje „taśmociąg” DMA tak, żeby wiedział, że jego celem jest rejestr wysyłania
 * tego konkretnego portu UART, i rejestruje funkcję wywoływaną po zakończeniu wysyłki.
 */
void NXP_Uart::initDMA() {
    DMAenable = true;

    dmaTX.init(DMAcallback, (uint32_t*)this);
    dmaTX.setDestinationAddress((uint32_t)(&uart->D));
    dmaTX.setSourceAddress((uint32_t)dmaInitBuffer, 0);
    dmaTX.setInitialValues();
}

/**
 * @brief Konstruktor rejestrujący instancję w tablicy `nxpUartHandlers` i inicjujący bufory kołowe.
 *
 * @param uart     Wskaźnik na peryferium `UART0`..`UART5`.
 * @param baudrate Prędkość transmisji [bps].
 * @param rxPin    Pin odbiorczy RX.
 * @param txPin    Pin nadawczy TX.
 * @param dmaTX    Kanał DMA dla transmisji TX.
 *
 * W prostych słowach:
 * Zapisuje wskaźnik na ten obiekt w globalnej tablicy (żeby przerwanie wiedziało, który
 * obiekt zawołać) i przygotowuje bufory na dane przychodzące i wychodzące.
 */
NXP_Uart::NXP_Uart(UART_Type* uart, uint32_t baudrate, NXP_PORT& rxPin, NXP_PORT& txPin, NXP_DMA& dmaTX) :
    uart(uart), baudrate(baudrate), rxPin(rxPin), txPin(txPin), dmaTX(dmaTX), redirectHandler(nullptr) {
    if(UART0 == uart){
        nxpUartHandlers[0] = this;
    } else if(UART1 == uart){
        nxpUartHandlers[1] = this;
    } else if(UART2 == uart){
        nxpUartHandlers[2] = this;
    } else if(UART3 == uart){
        nxpUartHandlers[3] = this;
    } else if(UART4 == uart){
        nxpUartHandlers[4] = this;
    } else if(UART5 == uart){
        nxpUartHandlers[5] = this;
    }
    RingBuffer_Init(&rxRingBuffer, rxBuffer, rxBufferSize);
    RingBuffer_Init(&txRingBuffer, txBuffer, txBufferSize);
}

/**
 * @brief Konfiguruje sprzętowy moduł UART, wylicza dzielnik SBR, włącza FIFO i przerwania NVIC.
 *
 * Szczegóły obliczeń:
 * - Zegar modułu pobierany jest z `kCLOCK_FastPeriphClk`.
 * - Podstawowy dzielnik prędkości: `sbr = clock / (baudrate * 16)` (oversampling 16×).
 * - Porównywany jest błąd dla `sbr` oraz `sbr + 1` i wybierana wartość bliższa docelowej
 *   prędkości transmisji.
 * - `uart->C4 |= 9U` ustawia ułamkowe pole `BRFA` (dodatkowe 9/32 do dzielnika).
 * - `uart->PFIFO = 0xAA` włącza sprzętowe kolejki TX FIFO i RX FIFO.
 *
 * @note Przy ewentualnym użyciu wartości `clock / (sbr * 16) < baudrate` odejmowanie bez znaku
 *       w `baudDiff` może ulec niedomiarowi (underflow). W typowej konfiguracji `sbr` po dzieleniu
 *       całkowitym zaokrągla w dół, więc ułamek `clock / (sbr * 16)` jest `>= baudrate`.
 *
 * W prostych słowach:
 * Włącza zasilanie zegarem dla odpowiedniego portu UART, ustawia jego piny, wylicza
 * najdokładniejszy możliwy dzielnik dla zadanej prędkości (np. 115200 bodów), włącza
 * sprzętowe kolejki FIFO (żeby rzadziej budzić procesor) oraz aktywuje odbiór na przerwaniach.
 */
void NXP_Uart::init(){
    uint16_t sbr = 0;
    uint32_t baudDiff = 0;

    uint32_t clock =  CLOCK_GetFreq(kCLOCK_FastPeriphClk);

    // Włączenie zegara dla odpowiedniego modułu UART (UART0..3 w SCGC4, UART4..5 w SCGC1).
    if(uart == UART0){
        SIM->SCGC4 |= SIM_SCGC4_UART0_MASK;
    } else if(uart == UART1){
        SIM->SCGC4 |= SIM_SCGC4_UART1_MASK;
    } else if(uart == UART2){
        SIM->SCGC4 |= SIM_SCGC4_UART2_MASK;
    } else if(uart == UART3){
        SIM->SCGC4 |= SIM_SCGC4_UART3_MASK;
    } else if(uart == UART4){
        SIM->SCGC1 |= SIM_SCGC1_UART4_MASK;
    } else if(uart == UART5){
        SIM->SCGC1 |= SIM_SCGC1_UART5_MASK;
    } else {
        return;
    }

    // Ustawienie funkcji alternatywnej pinów jako UART (RX i TX).
    rxPin.setMux();
    txPin.setMux();

    // Wyliczanie 13-bitowego dzielnika baudrate SBR (oversampling 16×):
    // baud = clock / (16 * sbr)  =>  sbr = clock / (16 * baud)
    sbr = clock / (baudrate * 16);
    if (sbr == 0){
        sbr = 1;
    }

    // Sprawdzenie, czy sbr+1 nie daje mniejszego błędu prędkości transmisji niż sbr.
    baudDiff = (clock / (sbr * 16)) - baudrate;
    if (baudDiff > (baudrate - (clock / (16 * (sbr + 1))))) {
        sbr++;
    }

    // Podział 13-bitowej wartości SBR na starszą część (BDH) i młodszą (BDL).
    uart->BDH = (uart->BDH & ~UART_BDH_SBR_MASK) | (uint8_t)(sbr >> 8);
    uart->BDL = (uint8_t)sbr;

    uart->C2 |= UART_C2_TE_MASK | UART_C2_RE_MASK; // Włączenie nadajnika (TE) i odbiornika (RE).
    uart->C1 = 0;      // Standardowa ramka: 8 bitów danych, brak parzystości.
    uart->C4 |= 9U;    // Korekta ułamkowa BRFA (9/32) poprawiająca dopasowanie baudrate.

    // Włączenie sprzętowych buforów TX FIFO i RX FIFO (bity TXFE/RXFE + rozmiar FIFO).
    uart->PFIFO = 0xAA;

    enableInterrupt(InterruptType::RX_FULL);

    // Wyczyść oczekujące flagi i włącz przerwanie w kontrolerze przerwań NVIC.
    if(UART0 == uart){
        NVIC_ClearPendingIRQ(UART0_RX_TX_IRQn);
        NVIC_EnableIRQ(UART0_RX_TX_IRQn);
    } else if(UART1 == uart){
        NVIC_ClearPendingIRQ(UART1_RX_TX_IRQn);
        NVIC_EnableIRQ(UART1_RX_TX_IRQn);
    } else if(UART2 == uart){
        NVIC_ClearPendingIRQ(UART2_RX_TX_IRQn);
        NVIC_EnableIRQ(UART2_RX_TX_IRQn);
    } else if(UART3 == uart){
        NVIC_ClearPendingIRQ(UART3_RX_TX_IRQn);
        NVIC_EnableIRQ(UART3_RX_TX_IRQn);
    } else if(UART4 == uart){
        NVIC_ClearPendingIRQ(UART4_RX_TX_IRQn);
        NVIC_EnableIRQ(UART4_RX_TX_IRQn);
    } else if(UART5 == uart){
        NVIC_ClearPendingIRQ(UART5_RX_TX_IRQn);
        NVIC_EnableIRQ(UART5_RX_TX_IRQn);
    }
}

/**
 * @brief Niezaimplementowana funkcja obsługi cyklicznej.
 *
 * W prostych słowach:
 * Puste miejsce zostawione na przyszłe przetwarzanie danych UART w pętli głównej.
 */
void NXP_Uart::proc() {
    // todo implement when read method will be ready
}

/**
 * @brief Umieszcza blok danych w `txRingBuffer` w sekcji krytycznej i uruchamia wysyłanie.
 *
 * @param data   Wskaźnik na dane źródłowe.
 * @param length Liczba bajtów do wpisania.
 *
 * @note Przerwania są chwilowo wyłączane (`__disable_irq()`/`__enable_irq()`), aby przerwanie
 *       `UART_IRQ` nie modyfikowało jednocześnie wskaźników `txRingBuffer`.
 *
 * W prostych słowach:
 * Na moment blokuje przerwania, kopiuje całą paczkę znaków do kolejki wysyłania,
 * odblokowuje przerwania i — jeśli DMA akurat nie nadaje — każe UART-owi zacząć wysyłkę.
 */
void NXP_Uart::write(void const* data, uint16_t length){
    // Sekcja krytyczna: ochrona bufora kołowego przed równoczesnym dostępem z ISR.
    __disable_irq();
    // put data to ring buffer
    for(uint16_t i=0; i<length; i++){
        RingBuffer_PutChar(&txRingBuffer, *(reinterpret_cast<char*>(const_cast<void*>(data)) + i));
    }
    // exit critical section
    __enable_irq();
    if (!DMAworking) {
        // Włączenie przerwania pustego nadajnika — dalsze bajty wyślą się w UART_IRQ.
        enableInterrupt(InterruptType::TX_EMPTY);
    }

}

/**
 * @brief Umieszcza pojedynczy bajt w `txRingBuffer` w sekcji krytycznej i uruchamia wysyłanie.
 *
 * @param data Bajt do wysłania.
 *
 * W prostych słowach:
 * Bezpiecznie dokłada jeden znak do kolejki nadawczej i budzi wysyłanie, jeśli DMA jest wolne.
 */
void NXP_Uart::write(uint8_t data) {
    // Sekcja krytyczna: ochrona bufora kołowego przed równoczesnym dostępem z ISR.
    __disable_irq();
    // put data to ring buffer
    RingBuffer_PutChar(&txRingBuffer, data);
    // exit critical section
    __enable_irq();
    if (!DMAworking) {
        // Włączenie przerwania pustego nadajnika — bajt zostanie wysłany w UART_IRQ.
        enableInterrupt(InterruptType::TX_EMPTY);
    }
}

/**
 * @brief Pobiera jeden bajt z `rxRingBuffer`.
 *
 * @return Odebrany bajt.
 *
 * @note Ze względu na `static uint8_t c`, jeśli bufor jest pusty, funkcja zwróci
 *       ostatnio odczytany wcześniej bajt (warto najpierw sprawdzić `isBufferEmpty()`).
 *
 * W prostych słowach:
 * Wyciąga jeden znak z kolejki odbiorczej — najlepiej najpierw upewnić się, że kolejka
 * nie jest pusta.
 */
uint8_t NXP_Uart::read() {
    static uint8_t c;
    RingBuffer_GetChar(&rxRingBuffer, &c);
    return c;
}

/**
 * @brief Odczytuje `length` bajtów z `rxRingBuffer` do wskazanego bufora.
 *
 * @param buffer Bufor docelowy (ignorowane, jeśli `nullptr`).
 * @param length Oczekiwana liczba bajtów (odczyt zachodzi tylko, jeśli wszystkie są już w buforze).
 *
 * W prostych słowach:
 * Odczytuje całą paczkę bajtów naraz, ale tylko wtedy, gdy tyle danych faktycznie zdążyło już przyjść.
 */
void NXP_Uart::read(uint8_t* buffer, uint16_t length){
    if(buffer != nullptr){
        if(length <= RingBuffer_GetLen(&rxRingBuffer)){
            for(auto i=0; i<length; i++){
                RingBuffer_GetChar(&rxRingBuffer, &buffer[i]);
            }
        }
    }
}

/**
 * @brief Sprawdza, czy w buforze odbiorczym nie ma oczekujących danych.
 *
 * @return `true`, gdy `rxRingBuffer` jest pusty.
 *
 * W prostych słowach:
 * Zwraca prawdę, jeśli nie ma żadnych nowych bajtów do odczytania.
 */
bool NXP_Uart::isBufferEmpty(){
    return RingBuffer_IsEmpty(&rxRingBuffer);
}

/**
 * @brief Zwraca liczbę bajtów zgromadzonych w `rxRingBuffer`.
 *
 * @return Liczba nieodczytanych bajtów.
 *
 * W prostych słowach:
 * Podaje, ile bajtów czeka aktualnie w buforze odbiorczym.
 */
uint16_t NXP_Uart::getBufferLevel(){
    return RingBuffer_GetLen(&rxRingBuffer);
}

/**
 * @brief Opróżnia bufor odbiorczy `rxRingBuffer`.
 *
 * W prostych słowach:
 * Kasuje wszystkie oczekujące odebrane bajty.
 */
void NXP_Uart::flushRxBuffer(){
    RingBuffer_Clear(&rxRingBuffer);
}

/**
 * @brief Ustawia bit zezwolenia na wskazane przerwanie w rejestrze `UART->C2`.
 *
 * @param interrupt Maska przerwania z `NXP_Uart::InterruptType`.
 *
 * W prostych słowach:
 * Włącza wybrane przerwanie UART.
 */
void NXP_Uart::enableInterrupt(InterruptType interrupt){
    uart->C2 |= static_cast<uint8_t >(interrupt);
}

/**
 * @brief Kasuje bit zezwolenia na wskazane przerwanie w rejestrze `UART->C2`.
 *
 * @param interrupt Maska przerwania z `NXP_Uart::InterruptType`.
 *
 * W prostych słowach:
 * Wyłącza wybrane przerwanie UART.
 */
void NXP_Uart::disableInterrupt(InterruptType interrupt){
    uart->C2 &= ~(static_cast<uint8_t >(interrupt));
}

/**
 * @brief Wspólna funkcja obsługi przerwań RX i TX dla wszystkich instancji `UART0..UART5`.
 *
 * Obsługa nadawania (`UART_S1_TDRE_MASK`):
 * 1. Jeśli w `txRingBuffer` są bajty — wysyła kolejny do `uart->D`.
 * 2. Jeśli `txRingBuffer` jest pusty — sprawdza kolejkę DMA (`dmaData`):
 *    - gdy pusta, wyłącza przerwanie `TX_EMPTY`;
 *    - gdy czeka paczka DMA, wywołuje `sendDma()` (przekazanie pałeczki do DMA).
 *
 * Obsługa odbioru (`UART_S1_RDRF_MASK`):
 * - jeśli ustawiono `redirectHandler`, przekazuje bajt bezpośrednio do tej funkcji;
 * - w przeciwnym razie zapisuje go w `rxRingBuffer`.
 *
 * @param nxpUartHandler Wskaźnik na obiekt `NXP_Uart`, który zgłosił przerwanie.
 *
 * W prostych słowach:
 * To „dyspozytornia” UART-u uruchamiana automatycznie przez sprzęt, gdy można wysłać
 * kolejny bajt albo gdy właśnie przyszedł nowy bajt. Najpierw wysyła zwykłe znaki z bufora,
 * a potem płynnie odpala czekające transfery DMA.
 */
void UART_IRQ(NXP_Uart* nxpUartHandler) {
    // --- Gałąź nadawania (TDRE = Transmit Data Register Empty) ---
    if(nxpUartHandler->uart->S1 & UART_S1_TDRE_MASK){
        nxpUartHandler->uart->S1 |= UART_S1_TDRE_MASK;
        uint8_t c;
        if (RingBuffer_GetChar(&(nxpUartHandler->txRingBuffer), &c)) {
            nxpUartHandler->uart->D = c;
        } else {
            // Bufor kołowy jest pusty: sprawdź, czy czekają transfery DMA.
            if (nxpUartHandler->dmaData.isEmpty()) {
                nxpUartHandler->disableInterrupt(NXP_Uart::InterruptType::TX_EMPTY);
            } else {
                // Przekazanie nadawania do DMA (handoff IRQ -> DMA).
//                __disable_irq();
                nxpUartHandler->sendDma();
//                __enable_irq();
            }
        }
    }
    // --- Gałąź odbioru (RDRF = Receive Data Register Full) ---
    if (nxpUartHandler->uart->S1 & UART_S1_RDRF_MASK) {
        nxpUartHandler->uart->S1 |= UART_S1_RDRF_MASK;
        if (nxpUartHandler->redirectHandler) {
            // Bezpośrednie przekazanie bajtu do zewnętrznego handlera (np. parsera komend).
            nxpUartHandler->redirectHandler(nxpUartHandler->uart->D);
        } else {
            RingBuffer_PutChar(&(nxpUartHandler->rxRingBuffer), nxpUartHandler->uart->D);
        }
    }
}

extern "C" {
/** @brief Wektor przerwania RX/TX dla UART0 — przekazuje obsługę do `UART_IRQ`. */
void UART0_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[0]);
}

/** @brief Wektor przerwania RX/TX dla UART1 — przekazuje obsługę do `UART_IRQ`. */
void UART1_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[1]);
}

/** @brief Wektor przerwania RX/TX dla UART2 — przekazuje obsługę do `UART_IRQ`. */
void UART2_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[2]);
}

/** @brief Wektor przerwania RX/TX dla UART3 — przekazuje obsługę do `UART_IRQ`. */
void UART3_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[3]);
}

/** @brief Wektor przerwania RX/TX dla UART4 — przekazuje obsługę do `UART_IRQ`. */
void UART4_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[4]);
}

/** @brief Wektor przerwania RX/TX dla UART5 — przekazuje obsługę do `UART_IRQ`. */
void UART5_RX_TX_IRQHandler() {
    UART_IRQ(nxpUartHandlers[5]);
}
}