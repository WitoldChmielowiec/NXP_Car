//
// Created by Kamil on 03.01.2020.
//

/**
 * @file ring_buffer.h
 * @brief Ogólnego przeznaczenia bufor kołowy (kolejka FIFO) napisany w języku C.
 *
 * Przechowuje bajty (`uint8_t`) w dostarczonym przez użytkownika obszarze pamięci bez
 * dynamicznej alokacji. Wykorzystywany m.in. w `NXP_Uart` do buforowania danych RX i TX
 * pomiędzy pętlą główną a przerwaniami.
 *
 * @warning Moduł sam w sobie nie zapewnia synchronizacji wielowątkowej ani ochrony przed
 *          przerwaniami — jeśli z bufora korzysta jednocześnie pętla główna i przerwanie (ISR),
 *          należy zabezpieczyć dostęp (np. przez `__disable_irq()` / `__enable_irq()`).
 *
 * W prostych słowach:
 * Wyobraź sobie kolejkę bajtów ustawionych w kółko: gdy wskaźnik dotrze do końca tablicy,
 * zawija się na jej początek. Dzięki temu możemy bezpiecznie odkładać i odbierać dane
 * z UART-u w kolejności „kto pierwszy wszedł, ten pierwszy wyszedł” (FIFO).
 */

#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @addtogroup DRIVERS
 * @{
 */

/** @defgroup RING_BUFFER Moduł dostarczający prosty, ogólnego przeznaczenia bufor kołowy (FIFO).
 * @{
 */

/**
 * @brief Struktura opisująca stan bufora kołowego.
 *
 * Licznik `count` pozwala wykorzystać 100% pojemności `dataBuffer` (bez tracenia jednego
 * bajtu na rozróżnianie stanu pustego od pełnego).
 *
 * W prostych słowach:
 * Przechowuje adres tablicy z danymi, jej rozmiar, liczbę zapisanych aktualnie bajtów
 * oraz dwa palce (wskaźniki): gdzie wstawić kolejny bajt (`head`) i skąd odczytać
 * najstarszy (`tail`).
 */
typedef struct {
    /// Wskaźnik na obszar pamięci przechowujący dane bufora.
    uint8_t *dataBuffer;
    /// Całkowity rozmiar bufora danych w bajtach.
    size_t dataBufferSize;
    /// Liczba bajtów aktualnie przechowywanych w buforze.
    size_t count;
    /// Wskaźnik na miejsce zapisu następnego bajtu w buforze.
    uint8_t *head;
    /// Wskaźnik na następny bajt do odczytania z bufora.
    uint8_t *tail;
} RingBuffer;

/**
 * @brief Inicjalizuje strukturę bufora kołowego i wiąże ją z tablicą pamięci.
 *
 * @param ringBuffer     Wskaźnik na strukturę \ref RingBuffer.
 * @param dataBuffer     Wskaźnik na tablicę bajtów, w której będą przechowywane dane.
 * @param dataBufferSize Rozmiar tablicy `dataBuffer` w bajtach (musi być `> 0`).
 * @return `true`, jeśli wszystkie argumenty są poprawne i inicjalizacja się powiodła; `false` w przeciwnym razie.
 *
 * W prostych słowach:
 * Ustawia bufor na start: podpina tablicę w pamięci i ustawia wskaźniki odczytu
 * oraz zapisu na jej początek.
 */
bool RingBuffer_Init(RingBuffer *ringBuffer, uint8_t *dataBuffer, size_t dataBufferSize);

/**
 * @brief Czyści zawartość bufora kołowego (zeruje licznik i resetuje wskaźniki).
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @return `true`, jeśli operacja się powiodła; `false` dla `NULL`.
 *
 * W prostych słowach:
 * Błyskawicznie „opróżnia” kolejkę — same stare bajty zostają w pamięci, ale bufor
 * uznaje się za pusty i gotowy do zapisu od początku.
 */
bool RingBuffer_Clear(RingBuffer *ringBuffer);

/**
 * @brief Sprawdza, czy bufor kołowy jest pusty.
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @return `true`, jeśli bufor nie zawiera żadnych danych (lub dla `NULL`).
 *
 * W prostych słowach:
 * Odpowiada na pytanie: „czy w kolejce nic nie czeka?”.
 */
bool RingBuffer_IsEmpty(const RingBuffer *ringBuffer);

/**
 * @brief Zwraca liczbę bajtów aktualnie przechowywanych w buforze.
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @return Liczba zajętych bajtów w buforze (`0` dla `NULL`).
 *
 * W prostych słowach:
 * Mówi, ile bajtów stoi teraz w kolejce i czeka na odczyt.
 */
size_t RingBuffer_GetLen(const RingBuffer *ringBuffer);

/**
 * @brief Zwraca całkowitą pojemność bufora w bajtach.
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @return Maksymalna liczba bajtów, jaką bufor może pomieścić (`0` dla `NULL`).
 *
 * W prostych słowach:
 * Podaje, jak duża jest cała kolejka.
 */
size_t RingBuffer_GetCapacity(const RingBuffer *ringBuffer);

/**
 * @brief Zwraca ilość wolnego miejsca pozostałego w buforze (w bajtach).
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @return Liczba bajtów, jakie można jeszcze dopisać do bufora (`0` dla `NULL`).
 *
 * W prostych słowach:
 * Podaje, ile jeszcze nowych znaków zmieści się, zanim kolejka się zapełni.
 */
size_t RingBuffer_GetSpace(const RingBuffer *ringBuffer);

/**
 * @brief Dopisuje pojedynczy bajt na koniec kolejki (bufora kołowego).
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @param c          Bajt do dopisania.
 * @return `true`, jeśli bajt został dodany; `false`, gdy bufor jest pełny lub `ringBuffer == NULL`.
 *
 * W prostych słowach:
 * Wrzuca jeden bajt na koniec kolejki; jeśli bufor jest już pełny, nic nie nadpisuje
 * i zwraca `false`.
 */
bool RingBuffer_PutChar(RingBuffer *ringBuffer, uint8_t c);

/**
 * @brief Pobiera (i usuwa z kolejki) najstarszy bajt z bufora kołowego.
 *
 * @param ringBuffer Wskaźnik na strukturę \ref RingBuffer.
 * @param c          Wskaźnik na zmienną, w której zostanie zapisany pobrany bajt.
 * @return `true`, jeśli bajt został pobrany; `false`, gdy bufor jest pusty lub przekazano `NULL`.
 *
 * W prostych słowach:
 * Wyjmuje pierwszy bajt stojący na początku kolejki i zapisuje go pod wskazanym adresem.
 */
bool RingBuffer_GetChar(RingBuffer *ringBuffer, uint8_t *c);

/**
 *   @}
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif  // RING_BUFFER_H

