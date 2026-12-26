/**
 * @file ring_buffer.c
 * @brief Implementacja operacji na buforze kołowym (kolejce FIFO) typu `RingBuffer`.
 *
 * Wykorzystuje asercje `assert()` do wykrywania błędów przekazania `NULL` lub zerowego
 * rozmiaru w kompilacjach debugowych oraz dodatkowe sprawdzenia `if`, by bezpiecznie
 * zwrócić `false`/`0` w kompilacjach produkcyjnych (`NDEBUG`).
 *
 * W prostych słowach:
 * Implementuje dopisywanie, odczyt, czyszczenie i sprawdzanie zajętości kolejki
 * bajtów w pamięci (zawijającej się w kółko po dojściu do końca tablicy).
 */

#include "ring_buffer.h"
#include <assert.h>

/**
 * @brief Inicjalizuje strukturę bufora kołowego.
 * @param ringBuffer     Wskaźnik na strukturę bufora.
 * @param dataBuffer     Tablica pamięci przechowująca dane.
 * @param dataBufferSize Rozmiar tablicy w bajtach (`> 0`).
 * @return `true` przy poprawnych argumentach, inaczej `false`.
 *
 * W prostych słowach:
 * Łączy strukturę bufora z konkretną tablicą i ustawia stan początkowy jako pusty.
 */
bool RingBuffer_Init(RingBuffer *ringBuffer, uint8_t *dataBuffer, size_t dataBufferSize) {
    assert(ringBuffer);
    assert(dataBuffer);
    assert(dataBufferSize > 0);

    if ((ringBuffer) && (dataBuffer) && (dataBufferSize > 0)) {
        ringBuffer->dataBuffer = dataBuffer;
        ringBuffer->dataBufferSize = dataBufferSize;
        ringBuffer->count = 0;
        ringBuffer->head = dataBuffer;
        ringBuffer->tail = dataBuffer;
        return true;
    }

    return false;
}

/**
 * @brief Resetuje bufor do stanu pustego bez fizycznego zerowania pamięci.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @return `true` przy poprawnym wskaźniku, inaczej `false`.
 *
 * W prostych słowach:
 * Ustawia licznik na 0 i cofa oba wskaźniki na początek tablicy.
 */
bool RingBuffer_Clear(RingBuffer *ringBuffer) {
    assert(ringBuffer);

    if (ringBuffer) {
        ringBuffer->count = 0;
        ringBuffer->head = ringBuffer->dataBuffer;
        ringBuffer->tail = ringBuffer->dataBuffer;
        return true;
    }
    return false;
}

/**
 * @brief Sprawdza, czy bufor jest pusty (`count == 0`).
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @return `true`, jeśli brak danych (lub dla `NULL`).
 *
 * W prostych słowach:
 * Zwraca prawdę, gdy nie ma w buforze żadnego bajtu do odczytu.
 */
bool RingBuffer_IsEmpty(const RingBuffer *ringBuffer) {
    assert(ringBuffer);

    if (ringBuffer) {
        return (ringBuffer->count == 0);
    }

    return true;
}

/**
 * @brief Zwraca bieżącą liczbę bajtów w buforze.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @return Liczba zapisanych bajtów.
 *
 * W prostych słowach:
 * Oddaje wartość licznika `count`.
 */
size_t RingBuffer_GetLen(const RingBuffer *ringBuffer) {
    assert(ringBuffer);

    if (ringBuffer) {
        return ringBuffer->count;
    }
    return 0;
}

/**
 * @brief Zwraca całkowity rozmiar bufora w bajtach.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @return Pojemność `dataBufferSize`.
 *
 * W prostych słowach:
 * Zwraca maksymalną liczbę bajtów, jaka mieści się w kolejce.
 */
size_t RingBuffer_GetCapacity(const RingBuffer *ringBuffer) {
    assert(ringBuffer);

    if (ringBuffer) {
        return ringBuffer->dataBufferSize;
    }
    return 0;
}

/**
 * @brief Zwraca liczbę wolnych bajtów w buforze.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @return Różnica `dataBufferSize - count`.
 *
 * W prostych słowach:
 * Liczy, ile jeszcze bajtów można bezpiecznie dopisać.
 */
size_t RingBuffer_GetSpace(const RingBuffer *ringBuffer) {
    assert(ringBuffer);
    if (ringBuffer) {
        return ringBuffer->dataBufferSize - ringBuffer->count;
    }
    return 0;
}

/**
 * @brief Zapisuje jeden bajt w miejscu wskazywanym przez `head` i zawija wskaźnik na końcu tablicy.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @param c          Bajt do zapisania.
 * @return `true` po udanym zapisie, `false` gdy bufor jest pełny lub `NULL`.
 *
 * W prostych słowach:
 * Wpisuje znak pod wskaźnik zapisu; gdy wskaźnik dojdzie do końca tablicy, wraca na początek.
 */
bool RingBuffer_PutChar(RingBuffer *ringBuffer, uint8_t c) {
    assert(ringBuffer);

    if ((ringBuffer) && (ringBuffer->count < ringBuffer->dataBufferSize)) {
        *ringBuffer->head = c;
        ringBuffer->count++;
        ringBuffer->head++;
        // Zawinięcie wskaźnika zapisu na początek bufora po osiągnięciu końca tablicy.
        if (ringBuffer->head >= ringBuffer->dataBuffer + ringBuffer->dataBufferSize) {
            ringBuffer->head = ringBuffer->dataBuffer;
        }
        return true;
    }
    return false;
}

/**
 * @brief Odczytuje jeden bajt z miejsca wskazywanego przez `tail` i zawija wskaźnik na końcu tablicy.
 * @param ringBuffer Wskaźnik na strukturę bufora.
 * @param c          Miejsce zapisu odczytanego bajtu.
 * @return `true` po udanym odczycie, `false` gdy bufor jest pusty lub przekazano `NULL`.
 *
 * W prostych słowach:
 * Odczytuje najstarszy znak spod wskaźnika odczytu; po dojściu do końca tablicy zawija się na początek.
 */
bool RingBuffer_GetChar(RingBuffer *ringBuffer, uint8_t *c) {
    assert(ringBuffer);
    assert(c);

    if ((ringBuffer) && (c) && (ringBuffer->count)) {
        *c = *ringBuffer->tail;
        ringBuffer->count--;
        ringBuffer->tail++;
        // Zawinięcie wskaźnika odczytu na początek bufora po osiągnięciu końca tablicy.
        if (ringBuffer->tail >= ringBuffer->dataBuffer + ringBuffer->dataBufferSize) {
            ringBuffer->tail = ringBuffer->dataBuffer;
        }
        return true;
    }
    return false;
}
