/**
 * @file HALinia_DMA.h
 * @brief Pomocniczy menedżer alokacji kanałów kontrolera DMA (Direct Memory Access).
 *
 * W prostych słowach:
 * DMA to taki „kurier”, który sam przerzuca dane (np. wyniki z kamery/ADC albo znaki
 * z UART) między czujnikami a pamięcią RAM bez angażowania głównego procesora.
 * Ten plik stara się pilnować, żeby dwa różne urządzenia w aucie nie dostały tego samego
 * kanału kuriera (rezerwuje numery 0–31 za pomocą maski bitowej).
 *
 * @note Nazwa pliku zawiera literówkę (`HALinia_DMA.h` zamiast `HALina_DMA.h`).
 * @warning Brak `#include` nagłówka NXP SDK definiującego typ `dma_request_source_t` —
 *          plik korzystający z tego nagłówka musi dołączyć odpowiedni plik SDK wcześniej.
 */
#pragma once

#include <stdint.h>


/**
 * @class HALina_DMA
 * @brief Statyczny alokator kanałów DMA podzielonych na dwie grupy sprzętowe (0–15 oraz 16–31).
 *
 * W prostych słowach:
 * Trzyma jedną 32-bitową „listę zajętych miejsc” (`usedChannels`), gdzie każdy bit odpowiada
 * jednemu kanałowi DMA: `0` oznacza kanał wolny, a `1` zajęty.
 *
 * @note Klasa nie zapewnia synchronizacji wielowątkowej/przerwaniowej ani metody
 *       zwalniającej już przydzielony kanał.
 */
class HALina_DMA {
    /// Maska bitowa zajętych kanałów DMA (bit `i` = 1 oznacza, że kanał `i` jest już używany).
    inline static uint32_t usedChannels = 0;
public:
    /**
     * @brief Przydziela wolny kanał DMA odpowiadający grupie źródła żądania `source`.
     * @param source Źródło żądania DMA z SDK NXP. Bit `0x0100` wskazuje pierwszą grupę
     *               (kanały `0..15`), a bit `0x0200` drugą grupę (kanały `16..31`).
     * @return Numer przydzielonego kanału (`0..31`) lub `-1`, gdy nie udało się go przydzielić.
     *
     * W prostych słowach:
     * Gdy jakiś moduł (np. ADC kamery albo UART) chce własny kanał DMA, pyta tę funkcję
     * o wolny numer w odpowiedniej grupie sprzętowej i funkcja odhacza go w masce bitowej.
     *
     * @warning **ZNANY BŁĄD W KODZIE:** W obu pętlach `for` instrukcja `return -1;` znajduje się
     *          WEWNĄTRZ pętli zamiast po niej! Przez to funkcja sprawdza tylko pierwszy kanał
     *          każdej grupy (`i = 0` albo `i = 16`): jeśli jest już zajęty, natychmiast zwraca `-1`
     *          i nigdy nie sprawdza kanałów `1..15` ani `17..31`.
     */
    static int getDMAChannel(dma_request_source_t source) {
        // page 471 reference manual
        // Bit 8 (0x0100) w kodowaniu DMAMUX oznacza grupę 1 -> kanały 0..15.
        if (source & 0x0100u) { // get from first group
            for (uint8_t i=0; i <= 15; i++) {
                // Sprawdzenie, czy bit `i` w masce `usedChannels` jest wyzerowany (kanał wolny).
                if (!(usedChannels & (1u << i))) {
                    // Oznaczenie kanału `i` jako zajętego.
                    usedChannels |= (1u << i);
                    return i;
                }
                // UWAGA (błąd): ten return przerywa pętlę już po pierwszym zajętym kanale (i = 0).
                return -1;
            }
        // Bit 9 (0x0200) w kodowaniu DMAMUX oznacza grupę 2 -> kanały 16..31.
        } else if (source & 0x0200u) { // get from second group
            for (uint8_t i=16; i <= 31; i++) {
                if (!(usedChannels & (1u << i))) {
                    usedChannels |= (1u << i);
                    return i;
                }
                // UWAGA (błąd): ten return przerywa pętlę już po pierwszym zajętym kanale (i = 16).
                return -1;
            }
        } else {
            return -1;
        }
        return -1;
    }
};
