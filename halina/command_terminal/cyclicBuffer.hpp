/**
 * @license    BSD 3-Clause
 * @copyright  microHAL
 * @version    $Id$
 * @brief      Cyclic buffer template class
 *
 * @authors    Pawel Okas, Kubaszek Mateusz
 * created on: 13-03-2013
 * last modification: <DD-MM-YYYY>
 *
 * @copyright Copyright (c) 2013-2016, Paweł Okas
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
 *
 *     1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
 * 	   2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the
 * 	      documentation and/or other materials provided with the distribution.
 *     3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this
 *        software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * @file cyclicBuffer.hpp
 * @brief Szablonowa implementacja bufora cyklicznego (kolejki FIFO na stałej tablicy).
 *
 * W prostych słowach:
 * Bufor cykliczny to „taśmociąg w kształcie koła” — kiedy dochodzimy do końca tablicy
 * w pamięci, wskaźnik zawija się na początek. Używamy go w terminalu komend naszego
 * bolidu NXP Cup do bezpiecznego kolejkowania znaków przychodzących i wychodzących
 * przez UART bez dynamicznego przydzielania pamięci.
 */

#ifndef _MICROHAL_CYCLICBUFFER_H_
#define _MICROHAL_CYCLICBUFFER_H_

#include <cstddef>
#include <cstdint>
#include <cstring>

/**
 * @class CyclicBuffer
 * @brief Generyczny bufor cykliczny operujący na zewnętrznej tablicy pamięci typu `T`.
 * @tparam T Typ przechowywanych elementów (np. `char` lub `uint8_t`).
 *
 * Konwencja indeksowania:
 * - `writePos` i `readPos` wskazują ostatnio zapisaną / ostatnio odczytaną pozycję
 *   (początkowo oba mają wartość `0`).
 * - Zarówno zapis, jak i odczyt najpierw przesuwają odpowiedni indeks o 1 modulo `size`,
 *   dlatego pierwszy zapis trafia pod indeks `1` (przy `size > 1`), a gdy dojdzie do
 *   końca tablicy, zawija się do `0`.
 *
 * W prostych słowach:
 * Daje gotową kolejkę „pierwszy wszedł, pierwszy wyszedł” (FIFO) z dwoma wskazówkami:
 * gdzie piszemy i skąd czytamy. Klasa `CyclicBuffer` sama nie posiada pamięci — dostaje
 * wskaźnik na gotową tablicę (dla wygody istnieje klasa potomna `CyclicBuffer_data`).
 *
 * @warning Pola `writePos`, `readPos` i `count` są oznaczone jako `volatile`, ale operacje
 *          `count += ...` i `count -= ...` nie są atomowe — przy jednoczesnym dostępie
 *          z przerwania i pętli głównej należy używać sekcji krytycznej (wyłączenia przerwań).
 */
template <class T> class CyclicBuffer {
  public:
    /**
     * @brief Konstruuje bufor cykliczny na przekazanej tablicy pamięci.
     * @param data Wskaźnik na bufor roboczy o długości `size` elementów.
     * @param size Maksymalna pojemność bufora (w liczbie elementów typu `T`).
     *
     * W prostych słowach:
     * Podpina bufor do kawałka pamięci i ustawia wszystkie liczniki na zero (pusty bufor).
     */
    constexpr CyclicBuffer(T *const data, size_t size) noexcept : dataTab(data), size(size), writePos(0), readPos(0), count(0) {}

    /**
     * @brief Bezpiecznie dopisuje jeden element na koniec kolejki, jeśli jest wolne miejsce.
     * @param data Element do dopisania.
     * @return `true`, jeśli element został zapisany; `false`, gdy bufor był pełny.
     *
     * W prostych słowach:
     * Wkłada jedną rzecz na taśmociąg, wcześniej sprawdzając, czy nie jest już pełny.
     */
    inline bool append(T data) noexcept __attribute__((always_inline)) {
        if (isFull() == false) {
            append_unsafe(data);
            return true;
        }
        return false;
    }

    /**
     * @brief Dopisuje jeden element bez sprawdzania, czy bufor nie jest pełny.
     * @param data Element do dopisania.
     *
     * W prostych słowach:
     * Szybsza wersja `append` dla sytuacji, gdy sami wcześniej sprawdziliśmy wolne miejsce.
     * @warning Wywołanie na pełnym buforze nadpisze najstarsze dane i zwiększy `count` ponad `size`.
     */
    inline void append_unsafe(T data) noexcept __attribute__((always_inline)) {
        count+=1;
        // Zawijanie indeksu po osiągnięciu końca tablicy (`size`).
        writePos = (writePos + 1) % size;
        dataTab[writePos] = data;
    }

    /**
     * @brief Kopiuje blok elementów z tablicy `data` do bufora (tyle, ile się zmieści).
     * @param data Wskaźnik na dane źródłowe.
     * @param size Liczba elementów do zapisania.
     * @return Faktyczna liczba zapisanych elementów (`0`, gdy bufor pełny).
     *
     * W prostych słowach:
     * Zamiast wrzucać bajty po jednym, hurtowo kopiuje całą paczkę (`memcpy`). Jeśli paczka
     * nie mieści się przed końcem tablicy, dzieli ją na dwie części: do końca i od indeksu 0.
     *
     * @note Gdy `writePos == size - 1`, zmienna `firstPart` wynosi `0` i `memcpy` jest
     *       wywoływane z długością `0` oraz wskaźnikiem `dataTab + size` (technicznie formalne UB
     *       w standardzie C++, choć w praktyce nieszkodliwe na większości platform).
     */
    inline size_t write(const T *data, size_t size) noexcept {
        if (isFull() == false) {
            // Ograniczamy rozmiar zapisu do aktualnie wolnego miejsca.
            if (size > getFreeSpace())
                size = getFreeSpace();
            // calculate space of first part
            // Liczba ciągłych wolnych miejsc od (writePos + 1) do końca tablicy.
            size_t firstPart = this->size - writePos - 1;

            if (firstPart >= size) {
                // Cały blok mieści się bez zawijania.
                memcpy(dataTab + writePos + 1, data, size * sizeof(T));
                writePos += size;
            } else {
                // Podział na końcówkę tablicy oraz resztę od początku (indeks 0).
                memcpy(dataTab + writePos + 1, data, firstPart * sizeof(T));
                memcpy(dataTab, data + firstPart, (size - firstPart) * sizeof(T));
                writePos = size - firstPart - 1;
            }

            count += size;
            return size;
        }
        return 0;
    }

    /**
     * @brief Odczytuje i usuwa z kolejki blok elementów do tablicy `data`.
     * @param data Bufor docelowy na odczytane elementy.
     * @param size Maksymalna liczba elementów do odczytania.
     * @return Faktyczna liczba odczytanych elementów (`0`, gdy bufor pusty).
     *
     * W prostych słowach:
     * Wyjmuje naraz paczkę danych z kolejki — w razie potrzeby w dwóch kawałkach
     * (końcówka tablicy + początek od indeksu 0).
     *
     * @note Podobnie jak w `write()`, gdy `readPos == size - 1`, pierwsze `memcpy`
     *       dostaje długość `0` i wskaźnik na jeden element za końcem tablicy.
     */
    inline size_t read(T *data, size_t size) noexcept {
        if (isEmpty() == false) {
            if (size > getLength())
                size = getLength();
            // calculate first part size
            // Liczba ciągłych elementów od (readPos + 1) do końca tablicy.
            size_t firstPart = this->size - readPos - 1;

            if (firstPart >= size) {
                memcpy(data, dataTab + readPos + 1, size * sizeof(T));
                readPos += size;
            } else {
                // Dane zawijają się na początek tablicy -> dwa wywołania memcpy.
                memcpy(data, dataTab + readPos + 1, firstPart * sizeof(T));
                memcpy(data + firstPart, dataTab, (size - firstPart) * sizeof(T));
                readPos = size - firstPart - 1;
            }

            count -= size;
            return size;
        }
        return 0;
    }

    /**
     * This function return pointer to begin of data that can be read and size of data in one memory chunk
     */
    /**
     * @brief Zwraca wskaźnik i długość najdłuższego ciągłego bloku danych gotowych do odczytu.
     * @param[out] begin Referencja na wskaźnik, pod który zapisany zostanie początek danych.
     * @return Liczba kolejnych elementów leżących jednym ciągiem (bez zawinięcia) od `begin`.
     *
     * W prostych słowach:
     * Bardzo przydatne dla DMA: mówi „od tego adresu w RAM możesz bez zawijania przeczytać
     * tyle bajtów naraz”. (Nazwa metody ma literówkę: `Continous` zamiast `Continuous`.)
     */
    inline size_t getContinousPart(const T *&begin) const noexcept {
        // calculate end address
        /*const T **/ begin = getDataPointer();
        const T *end = &dataTab[size];
        // Nie możemy przekroczyć ani fizycznego końca tablicy, ani liczby zajętych elementów.
        size_t continousPart = end - begin;
        if (continousPart > getLength())
            continousPart = getLength();
        return continousPart;
    }

    /**
     * @brief Zwraca wskaźnik i długość najdłuższego ciągłego wolnego obszaru do zapisu.
     * @param[out] begin Referencja na wskaźnik wskazujący początek wolnego miejsca.
     * @return Liczba kolejnych wolnych pozycji (bez zawinięcia) lub `0`, gdy bufor jest pełny.
     *
     * W prostych słowach:
     * Odpowiednik `getContinousPart` dla zapisu (np. gdy DMA ma samo wpisać dane z UART).
     *
     * @note Parametr `begin` jest typu `const T *&` mimo że wskazuje wolny obszar do zapisu
     *       (aby zapisać tam dane, trzeba by użyć `const_cast` lub `getWritePointer()`).
     */
    inline size_t getEmptyContinousPart(const T *&begin) const noexcept {
        // calculate end address
        /*const T **/
        if (isFull())
            return 0;

        size_t tmp_writePos = (writePos + 1) % size;
        begin = &dataTab[tmp_writePos];

        const T *end = &dataTab[size];
        size_t continousPart = end - begin;

        if (continousPart > getFreeSpace())
            continousPart = getFreeSpace();
        return continousPart;
    }

    /**
     * @brief Ręcznie przesuwa wskaźnik odczytu o `pos` pozycji i zmniejsza licznik `count`.
     * @param pos Liczba elementów oznaczonych jako już odczytane (np. po zakończeniu transferu DMA).
     *
     * W prostych słowach:
     * Mówi buforowi „właśnie zużyłem `pos` bajtów na zewnątrz, zaktualizuj swój stan”.
     * @warning Brak zabezpieczenia przed przekroczeniem `getLength()` — wywołujący musi sam pilnować limitu.
     */
    inline void updateReadPointer(size_t pos) noexcept {
        readPos = (readPos + pos) % size;
        count -= pos;
    }

    /**
     * @brief Ręcznie przesuwa wskaźnik zapisu o `pos` pozycji i zwiększa licznik `count`.
     * @param pos Liczba elementów dopisanych zewnętrznie (np. przez DMA).
     *
     * W prostych słowach:
     * Mówi buforowi „DMA właśnie wpisało `pos` nowych bajtów, dolicz je do kolejki”.
     * @warning Brak zabezpieczenia przed przekroczeniem `getFreeSpace()` (w przeciwieństwie do `moveWritePointer`).
     */
    inline void updateWritePointer(size_t pos) noexcept {
        writePos = (writePos + pos) % size;
        count += pos;
    }

    /**
     * @brief Bezpiecznie pobiera i usuwa pierwszy element z kolejki.
     * @return Pobrany element lub wartość domyślna `T{}` (np. `0`/`'\0'`), jeśli bufor był pusty.
     *
     * W prostych słowach:
     * Wyjmuje jedną rzecz z przodu taśmociągu; jeśli nic tam nie ma, oddaje zero.
     * @note Gdy bufor jest pusty, zwracane `T{}` jest nieodróżnialne od normalnie zapisanego zera.
     */
    inline T get(void) noexcept __attribute__((always_inline)) {
        if (isNotEmpty()) {
            return get_unsafe();
        }
        return {};
    }

    /**
     * @brief Pobiera i usuwa pierwszy element bez sprawdzania, czy bufor nie jest pusty.
     * @return Pobrany element z bufora.
     *
     * W prostych słowach:
     * Szybsza wersja `get` używana wtedy, gdy wcześniej upewniliśmy się, że kolejka nie jest pusta.
     * @warning Wywołanie na pustym buforze spowoduje niedomiar `count` i zepsuje stan kolejki.
     */
    inline T get_unsafe(void) noexcept __attribute__((always_inline)) {
        count-=1;
        // Zawijanie indeksu odczytu po osiągnięciu końca tablicy (`size`).
        readPos = (readPos + 1) % size;
        return dataTab[readPos];
    }

    /**
     * @brief Kopiuje do `maxDataSize` elementów z kolejki BEZ ich usuwania (podgląd / peek).
     * @param data Bufor docelowy.
     * @param maxDataSize Maksymalna liczba elementów do skopiowania.
     * @return Faktyczna liczba skopiowanych elementów.
     *
     * W prostych słowach:
     * Pozwala „podejrzeć” zawartość kolejki, nie zdejmując z niej elementów.
     */
    inline size_t copyTo(T *data, size_t maxDataSize) noexcept {
        size_t dataToCopy;
        if (maxDataSize >= getLength()) {
            dataToCopy = getLength();
        } else {
            dataToCopy = maxDataSize;
        }
        // calculate space of first part
        // Odległość od pierwszego nieodczytanego elementu do końca fizycznej tablicy.
        size_t firstPart = this->size - ((readPos + 1) % size);

        if (firstPart >= dataToCopy) {
            memcpy(data, getDataPointer(), dataToCopy * sizeof(T));
        } else {
            memcpy(data, getDataPointer(), firstPart * sizeof(T));
            memcpy(data + firstPart, dataTab, (dataToCopy - firstPart) * sizeof(T));
        }

        return dataToCopy;
    }

    /**
     * @brief Sprawdza, czy bufor nie zawiera żadnych elementów.
     * @return `true`, gdy `count == 0`.
     * W prostych słowach: Czy kolejka jest pusta?
     */
    inline bool isEmpty(void) const noexcept __attribute__((always_inline)) { return count == 0; }

    /**
     * @brief Sprawdza, czy bufor zawiera co najmniej jeden element.
     * @return `true`, gdy `count != 0`.
     * W prostych słowach: Czy jest coś do przeczytania?
     */
    inline bool isNotEmpty(void) const noexcept __attribute__((always_inline)) { return count != 0; }

    /**
     * @brief Sprawdza, czy bufor jest całkowicie zapełniony.
     * @return `true`, gdy `count == size`.
     * W prostych słowach: Czy zabrakło już miejsca w kolejce?
     */
    inline bool isFull(void) const noexcept __attribute__((always_inline)) { return count == size; }

    /**
     * @brief Czyści bufor, resetując wskaźniki zapisu/odczytu oraz licznik elementów do zera.
     *
     * W prostych słowach:
     * „Wyrzuca wszystko” z kolejki (logicznie — starych bajtów w pamięci nie trzeba kasować).
     */
    inline void flush(void) noexcept __attribute__((always_inline)) {
        writePos = 0;
        readPos = 0;
        count = 0;
    }
    // todo optimalize
    /**
     * @brief Zwraca liczbę elementów aktualnie przechowywanych w buforze.
     * @return Aktualna liczba danych (`0..size`).
     * W prostych słowach: Ile bajtów właśnie czeka w kolejce?
     */
    inline size_t getLength(void) const noexcept __attribute__((always_inline)) { return count; }

    /**
     * @brief Zwraca całkowitą pojemność bufora (rozmiar tablicy bazowej).
     * @return Maksymalna liczba elementów `size`.
     * W prostych słowach: Ile maksymalnie bajtów zmieści się w kolejce (NIE ile jest teraz zajęte!).
     */
    inline size_t getSize(void) const noexcept __attribute__((always_inline)) { return size; }

    /**
     * @brief Zwraca liczbę wolnych miejsc w buforze.
     * @return Różnica `getSize() - getLength()`.
     * W prostych słowach: Ile jeszcze bajtów możemy bezpiecznie dopisać?
     */
    inline size_t getFreeSpace() const noexcept __attribute__((always_inline)) { return getSize() - getLength(); }

    /**
     * @brief Bezpiecznie przesuwa wskaźnik zapisu o maksymalnie tyle pozycji, ile jest wolnych.
     * @param positions Żądana liczba pozycji do przesunięcia.
     * @return Faktyczna liczba przesuniętych pozycji (ograniczona do `getFreeSpace()`).
     *
     * W prostych słowach:
     * Bezpieczna wersja `updateWritePointer`, która nie pozwoli wyjść poza wolne miejsce.
     */
    inline size_t moveWritePointer(size_t positions) noexcept __attribute__((always_inline)) {
        if (positions > getFreeSpace()) {
            positions = getFreeSpace();
        }
        writePos = (writePos + positions) % size;
        count += positions;
        return positions;
    }

  private:
    T *const dataTab;                       ///< Wskaźnik na zewnętrzną tablicę przechowującą elementy.
    const size_t size;                      ///< Stała pojemność tablicy `dataTab`.
    volatile size_t writePos, readPos, count; ///< Indeks ostatniego zapisu, odczytu i liczba zajętych elementów.

  public:
    /**
     * @brief Zwraca modyfikowalny wskaźnik na najstarszy nieodczytany element.
     * @return Wskaźnik `&dataTab[(readPos + 1) % size]`.
     * W prostych słowach: Pokazuje dokładny adres w RAM, gdzie czeka następny bajt do odczytu.
     */
    T *getDataPointer() noexcept { return &dataTab[(readPos + 1) % size]; }

    /**
     * @brief Zwraca modyfikowalny wskaźnik na miejsce, w które trafi kolejny zapis.
     * @return Wskaźnik `&dataTab[(writePos + 1) % size]`.
     * W prostych słowach: Pokazuje dokładny adres w RAM, gdzie można wpisać następny bajt.
     */
    T *getWritePointer() noexcept { return &dataTab[(writePos + 1) % size]; }

    /**
     * @brief Zwraca modyfikowalny wskaźnik na początek wewnętrznej tablicy bazowej.
     * @return Wskaźnik `dataTab`.
     * W prostych słowach: Adres pierwszego (zerowego) pola tablicy bufora.
     */
    T *getBufferPointer() noexcept { return dataTab; }

    /**
     * @brief Zwraca stały wskaźnik na najstarszy nieodczytany element.
     * @return Stały wskaźnik `&dataTab[(readPos + 1) % size]`.
     * W prostych słowach: Wersja tylko do odczytu metody `getDataPointer()`.
     */
    const T *getDataPointer() const noexcept { return &dataTab[(readPos + 1) % size]; }

    /**
     * @brief Zwraca stały wskaźnik na miejsce, w które trafi kolejny zapis.
     * @return Stały wskaźnik `&dataTab[(writePos + 1) % size]`.
     * W prostych słowach: Wersja tylko do odczytu metody `getWritePointer()`.
     */
    const T *getWritePointer() const noexcept { return &dataTab[(writePos + 1) % size]; }

    /**
     * @brief Zwraca stały wskaźnik na początek wewnętrznej tablicy bazowej.
     * @return Stały wskaźnik `dataTab`.
     * W prostych słowach: Wersja tylko do odczytu metody `getBufferPointer()`.
     */
    const T *getBufferPointer() const noexcept { return dataTab; }
};

/**
 * @class CyclicBuffer_data
 * @brief Wygodna podklasa `CyclicBuffer` posiadająca własną wewnętrzną tablicę o stałym rozmiarze.
 * @tparam T Typ przechowywanych elementów.
 * @tparam size Pojemność wewnętrznej tablicy `data`.
 *
 * W prostych słowach:
 * Gotowy „zestaw all-in-one” — zamiast samemu deklarować tablicę i przekazywać ją do
 * `CyclicBuffer`, piszesz po prostu `CyclicBuffer_data<char, 50> buf;` i od razu działa.
 */
template <class T, size_t size> class CyclicBuffer_data : public CyclicBuffer<T> {
  public:
    /**
     * @brief Konstruktor podpinający własną tablicę `data` do klasy bazowej `CyclicBuffer<T>`.
     *
     * W prostych słowach:
     * Łączy wbudowaną pamięć obiektu z całą logiką bufora cyklicznego.
     */
    CyclicBuffer_data() : CyclicBuffer<T>(data, size) {}

  private:
    T data[size]; ///< Wbudowana statyczna tablica przechowująca dane bufora.
};
#endif // _MICROHAL_CYCLICBUFFER_H_