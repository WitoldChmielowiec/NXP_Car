/**
 * @file LineTracker.hpp
 * @brief Deklaracja klasy `LineTracker` — wyznaczanie pozycji toru z pojedynczej klatki kamery liniowej.
 *
 * W prostych słowach:
 * Ten plik opisuje „oko jednej kamery”. Dostaje pasek 128 pomiarów jasności, liczy
 * gdzie znajduje się środek toru, wygładza wynik i zlicza przejścia ciemne/jasne.
 * Każda kamera ma własny obiekt `LineTracker`, żeby nie mieszały swoich filtrów.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"

namespace kitty {

/**
 * @class LineTracker
 * @brief Wyznacza pozycję toru z jednej 128-pikselowej klatki kamery liniowej.
 *
 * W prostych słowach:
 * Przeniesiona ze starej wersji metoda `Algorithm::calculatePosition()`, ale bez
 * zależności od enkoderów i dyferencjału. Jeden obiekt na kamerę, dzięki czemu obie
 * kamery pamiętają własne filtry EMA oraz historię krawędzi linii.
 */
class LineTracker {
public:
    /**
     * @struct Snapshot
     * @brief Zrzut ostatniego przetworzonego stanu trackera (do telemetrii i debugowania).
     *
     * W prostych słowach:
     * Zestaw liczb opisujących, co tracker zobaczył w ostatniej klatce: pozycję toru,
     * jasność, znalezione krawędzie i liczbę przejść ciemne/jasne.
     */
    struct Snapshot {
        float    position         = 0.0f; ///< Surowa odchyłka od środka kadru, zakres około [-64, +64].
        float    filteredPosition = 0.0f; ///< Pozycja po filtrze EMA i offsecie montażowym; używana do skręcania.
        uint32_t brightness       = 0;    ///< Średnia jasność ostatniej klatki.
        uint32_t brightnessMean   = 0;    ///< Długookresowa średnia jasności (filtr EMA) — adaptacyjny próg.
        uint32_t leftEdge         = 0;    ///< Indeks krawędzi znalezionej od wysokich indeksów w stronę środka.
        uint32_t rightEdge        = 0;    ///< Indeks krawędzi znalezionej od niskich indeksów w stronę środka.
        uint8_t  crossings        = 0;    ///< Stabilne przejścia ciemne<->jasne w przefiltrowanej klatce.
        bool     valid            = false;///< `true` po przetworzeniu co najmniej jednej klatki.
    };

    /**
     * @brief Konstruktor trackera kamery.
     * @param params Referencja do wspólnej konfiguracji parametrów.
     * @param slot Numer kanału kamery (`CameraSlot::A` lub `CameraSlot::B`).
     *
     * W prostych słowach:
     * Podłącza ustawienia i zapamiętuje, dla której kamery pracuje, po czym zeruje swój stan.
     */
    LineTracker(const Params& params, CameraSlot slot);

    /**
     * @brief Przetwarza jedną surową klatkę i zwraca przefiltrowaną pozycję toru.
     * @param raw Surowa klatka 128 próbek jasności z kamery liniowej.
     * @param nowMs Aktualny czas systemowy [ms] (na razie nieużywany).
     * @return Pozycja toru po filtrze EMA i z uwzględnieniem offsetu montażowego kamery.
     *
     * W prostych słowach:
     * Główna funkcja „oka”: liczy średnią jasność, szuka ciemnych krawędzi linii po obu
     * stronach poprzedniego środka, wyznacza nowy środek, wygładza go i dodatkowo
     * filtruje całą klatkę przed zliczaniem przejść.
     */
    float process(const LineFrame& raw, uint32_t nowMs);

    /**
     * @brief Czyści filtry, historię krawędzi i znaczniki poprzednich klatek.
     *
     * W prostych słowach:
     * Wywoływane przed nowym przejazdem, żeby auto nie startowało z pozycją i jasnością
     * zapamiętaną z poprzedniego biegu.
     */
    void reset();

    /** @brief Zwraca ostatni zrzut stanu trackera (odczyty jasności, krawędzi, pozycji i przejść). */
    const Snapshot& snapshot() const { return snapshot_; }
    /** @brief Zwraca czasowo przefiltrowaną klatkę używaną do detekcji przejść i wzorca. */
    const LineFrame& filteredFrame() const { return filtered_; }

private:
    static constexpr int kSearchOffset = 10; ///< Margines (w pikselach) od poprzedniego środka, od którego skanujemy w stronę brzegów.

    /**
     * @brief Filtruje czasowo każdy piksel klatki filtrem EMA.
     * @param raw Surowa klatka 128 próbek jasności.
     *
     * W prostych słowach:
     * Miesza nową klatkę z poprzednią przefiltrowaną klatką, żeby wygładzić migotanie
     * pojedynczych pikseli przed liczeniem przejść i szukaniem wzorca.
     */
    void applyFrameFilter(const LineFrame& raw);
    /**
     * @brief Zlicza stabilne przejścia ciemne<->jasne w przefiltrowanej klatce.
     *
     * W prostych słowach:
     * Przechodzi po pikselach (z pominięciem marginesu `crossingsCut` po bokach) i liczy
     * miejsca, gdzie dwie kolejne próbki są ciemne, a dwie następne jasne (albo odwrotnie).
     */
    void findCrossings();

    const Params&  params_;                ///< Referencja do wspólnej konfiguracji parametrów.
    CameraSlot     slot_;                  ///< Numer kanału kamery, do której należy ten tracker.
    Snapshot       snapshot_{};            ///< Bieżący zrzut stanu trackera.
    LineFrame      filtered_{};            ///< Przefiltrowana czasowo klatka kamery.
    float          centerPixel_      = static_cast<float>(kLineCameraPixels) / 2.0f; ///< Szacowany środek toru w pikselach (aktualizowany po każdej klatce).
    float          filteredPosition_ = 0.0f; ///< Bieżąca pozycja toru po filtrze EMA.
    uint32_t       brightnessMean_   = 0;    ///< Długookresowa średnia jasność (filtr EMA).
    bool           hasFiltered_      = false; ///< `true`, gdy filtr klatki ma już pierwszą próbkę.
    bool           hasPosition_      = false; ///< `true`, gdy filtr pozycji ma już pierwszą próbkę.
};

} // namespace kitty
