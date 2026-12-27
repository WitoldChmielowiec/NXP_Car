/**
 * @file CameraFusion.hpp
 * @brief Deklaracja klasy `CameraFusion` — łączenie danych z obu kamer liniowych w jeden wynik dla sterownika napędu.
 *
 * W prostych słowach:
 * Ten plik opisuje „koordynatora wzroku” samochodu. Dwie kamery (pozioma i pionowa)
 * patrzą na tor niezależnie, a `CameraFusion` zbiera ich wyniki w jedną paczkę
 * `FusionOutput` i wskazuje, która kamera ma sterować kierownicą, a która szuka wzorca stopu.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"
#include "kitty/algorithms/LineTracker.hpp"
#include "kitty/algorithms/PatternDetector.hpp"

namespace kitty {

/**
 * @struct FusionOutput
 * @brief Połączony wynik z warstwy kamer przekazywany do sterownika napędu (`DriveController`).
 *
 * W prostych słowach:
 * To jedna „kartka z raportem” po każdej klatce: gdzie jest tor, ile było przejść
 * ciemne/jasne, czy wykryto wzorzec stopu oraz czy któraś z kamer właśnie dostała nową klatkę.
 */
struct FusionOutput {
    bool     hasTrack         = false; ///< Co najmniej jedna włączona kamera przetworzyła poprawną klatkę.
    float    trackPosition    = 0.0f;  ///< Pozycja toru (po filtrze) z preferowanej, poziomej kamery.
    float    rawPosition      = 0.0f;  ///< Niefiltrowana pozycja toru z preferowanej kamery.
    uint8_t  crossings        = 0;     ///< Liczba przejść ciemne<->jasne zgłoszona przez preferowaną kamerę.
    float    correlation      = 0.0f;  ///< Korelacja wzorca z preferowanej kamery.
    bool     patternDetected  = false; ///< `true` w cyklu, w którym zgłoszono zdarzenie wzorca.
    bool     horizontalFresh  = false; ///< `true`, gdy pozioma kamera dostarczyła nową klatkę od ostatniego odczytu.
    bool     verticalFresh    = false; ///< `true`, gdy pionowa kamera dostarczyła nową klatkę od ostatniego odczytu.
};

/**
 * @class CameraFusion
 * @brief Zarządza oboma kanałami kamer i łączy je w jeden wynik `FusionOutput`.
 *
 * W prostych słowach:
 * Klasa trzyma dwa niezależne „tory przetwarzania” (kanał A i B), z których każdy ma
 * własny `LineTracker` i `PatternDetector`. Role kamer (pozioma / pionowa / nieznana)
 * pochodzą z `Params`, więc można je zamienić bez zmian w kodzie. Kierowanie korzysta
 * z kamery poziomej, a gdy jej brak — z drugiej włączonej; wzorca szukają wszystkie włączone kamery.
 */
class CameraFusion {
public:
    /**
     * @brief Konstruktor koordynatora kamer.
     * @param params Referencja do wspólnej konfiguracji parametrów.
     *
     * W prostych słowach:
     * Podłącza wspólne ustawienia i tworzy dwa kanały kamer (A i B).
     */
    explicit CameraFusion(const Params& params);

    /**
     * @brief Zeruje filtry, detektory i flagi obu kamer przed nowym przejazdem.
     * @param nowMs Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * „Czyści głowę” obu kamer, żeby stara pozycja toru i wzorzec z poprzedniego biegu
     * nie wpływały na nowy start.
     */
    void reset(uint32_t nowMs);

    /**
     * @brief Podaje nową klatkę dla wskazanego kanału kamery i odświeża wynik połączony.
     * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @param raw Surowa klatka 128 próbek z kamery liniowej.
     * @param nowMs Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * Przetwarza klatkę w odpowiednim kanale (śledzenie linii i szukanie wzorca),
     * a klatki kamer wyłączonych w ustawieniach są po prostu pomijane.
     */
    void submit(CameraSlot slot, const LineFrame& raw, uint32_t nowMs);

    /**
     * @brief Zwraca najnowszy połączony wynik i zeruje jednorazowe flagi nowych klatek oraz wzorca.
     * @return Kopia bieżącego `FusionOutput` z bieżącego cyklu.
     *
     * W prostych słowach:
     * Oddaje sterownikowi gotowy raport z kamer i kasuje „jednorazówki” (nowa klatka,
     * wykryty wzorzec), żeby nie zostały zgłoszone drugi raz w następnym cyklu.
     */
    FusionOutput takeOutput();

    /**
     * @brief Zwraca ostatni przetworzony zrzut stanu wybranej kamery.
     * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @return Referencja do stałego zrzutu `LineTracker::Snapshot` (do telemetrii i debugowania).
     */
    const LineTracker::Snapshot& snapshot(CameraSlot slot) const;
    /**
     * @brief Zwraca ostatnią korelację wzorca dla wybranej kamery.
     * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @return Ostatnia wartość korelacji wzorca z tej kamery.
     */
    float correlation(CameraSlot slot) const;

private:
    /**
     * @struct Channel
     * @brief Pojedynczy kanał kamery: tracker linii, detektor wzorca i flagi jednorazowe.
     *
     * W prostych słowach:
     * Pakuje wszystko, co potrzebne jednej kamerze, żeby kanały A i B były niezależne od siebie.
     */
    struct Channel {
        LineTracker      tracker;       ///< Śledzenie linii toru dla tej kamery.
        PatternDetector  detector;      ///< Detektor wzorca stopu dla tej kamery.
        bool             fresh        = false; ///< `true`, gdy kanał dostał nową klatkę od ostatniego odczytu.
        bool             freshPattern = false; ///< `true`, gdy kanał zgłosił zdarzenie wzorca od ostatniego odczytu.

        /**
         * @brief Konstruktor kanału kamery.
         * @param params Referencja do wspólnej konfiguracji parametrów.
         * @param slot Numer kanału kamery (`CameraSlot::A` lub `CameraSlot::B`).
         */
        Channel(const Params& params, CameraSlot slot) : tracker(params, slot) {}
    };

    /**
     * @brief Wybiera kanał odpowiadający podanemu slotowi kamery.
     * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @return Referencja do wybranego kanału.
     */
    Channel& channel(CameraSlot slot);
    /**
     * @brief Stała wersja wyboru kanału odpowiadającego podanemu slotowi kamery.
     * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
     * @return Stała referencja do wybranego kanału.
     */
    const Channel& channel(CameraSlot slot) const;
    /**
     * @brief Przelicza wynik połączony `output_` na podstawie stanu obu kanałów i ustawień kamer.
     *
     * W prostych słowach:
     * Wybiera preferowaną kamerę (najpierw poziomą, potem inną włączoną), przepisuje jej
     * pozycję toru i liczbę przejść oraz zbiera zdarzenia wzorca z każdej włączonej kamery.
     */
    void refreshOutput();

    const Params& params_;      ///< Referencja do wspólnej konfiguracji parametrów.
    Channel       channelA_;    ///< Kanał kamery A.
    Channel       channelB_;    ///< Kanał kamery B.
    FusionOutput  output_{};    ///< Bieżący połączony wynik obu kamer.
};

} // namespace kitty
