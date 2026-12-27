/**
 * @file PatternDetector.hpp
 * @brief Deklaracja klasy `PatternDetector` — wykrywanie specjalnego wzorca na torze (strefa stopu / meta).
 *
 * W prostych słowach:
 * Ten plik opisuje „rozpoznawanie znaku specjalnego”. Porównuje kształt obrazu
 * z kamery liniowej z zapisanym szablonem 128 próbek za pomocą znormalizowanej
 * korelacji Pearsona i zgłasza jeden sygnał, gdy wzorzec pojawi się po raz pierwszy.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/Types.hpp"

#include <array>
#include <span>

namespace kitty {

/**
 * @class PatternDetector
 * @brief Wykrywa specjalny wzorzec na torze przez znormalizowaną korelację Pearsona z szablonem 128 próbek.
 *
 * W prostych słowach:
 * Jeden egzemplarz na kamerę, ponieważ kamera pozioma i pionowa mogą potrzebować
 * różnych szablonów po potwierdzeniu sposobu montażu. Klasa pamięta statystyki
 * szablonu, czas startu (blokada fałszywych detekcji) i stan „już widzę wzorzec”.
 */
class PatternDetector {
public:
    using Template = std::span<const float, kLineCameraPixels>; ///< Widok na 128-elementowy szablon wzorca.

    /**
     * @brief Konstruktor z wbudowanym domyślnym szablonem.
     *
     * W prostych słowach:
     * Używa szablonu nagranego starą kamerą poziomą, gotowego od razu do pracy.
     */
    PatternDetector();
    /**
     * @brief Konstruktor z własnym szablonem wzorca.
     * @param pattern Widok na 128 próbek szablonu wzorca.
     */
    explicit PatternDetector(Template pattern);

    /**
     * @brief Zwraca wbudowany domyślny szablon wzorca (128 próbek).
     * @return Stała referencja do tablicy domyślnego szablonu.
     */
    static const std::array<float, kLineCameraPixels>& defaultTemplate();

    /**
     * @brief Restartuje detekcję i blokadę startową od podanego czasu.
     * @param nowMs Aktualny czas systemowy [ms] — początek biegu.
     *
     * W prostych słowach:
     * Ustawia moment startu, od którego przez `patternDetectTimeoutMs` wzorzec jest
     * ignorowany, żeby auto nie pomyliło linii startu ze strefą stopu.
     */
    void reset(uint32_t nowMs);

    /**
     * @brief Podaje jedną czasowo przefiltrowaną klatkę i sprawdza, czy pojawił się wzorzec.
     * @param filtered Przefiltrowana czasowo klatka 128 próbek.
     * @param crossings Liczba przejść ciemne<->jasne w bieżącej klatce.
     * @param nowMs Aktualny czas systemowy [ms].
     * @param params Referencja do wspólnej konfiguracji parametrów.
     * @return `true` jednorazowo na każde zdarzenie wzorca (zbocze: gdy korelacja i liczba przejść spełniają kryteria).
     *
     * W prostych słowach:
     * Najpierw sprawdza blokadę startową, potem liczy podobieństwo obrazu do szablonu.
     * Jeśli podobieństwo i liczba przejść przekraczają progi, zgłasza wzorzec tylko raz —
     * dopóki wzorzec pozostaje widoczny, kolejnych zdarzeń nie ma.
     */
    bool update(const LineFrame& filtered, uint8_t crossings, uint32_t nowMs, const Params& params);

    /** @brief Zwraca ostatnią wartość korelacji wzorca z zakresu [-1, +1]. */
    float lastCorrelation() const { return lastCorrelation_; }
    /** @brief Zwraca `true`, gdy w ostatniej klatce wzorzec był uznany za widoczny. */
    bool  isActive() const { return active_; }

private:
    /**
     * @brief Liczy znormalizowaną korelację Pearsona między klatką a szablonem wzorca.
     * @param filtered Przefiltrowana czasowo klatka 128 próbek.
     * @return Współczynnik korelacji z zakresu [-1, +1] lub `0` dla zbyt płaskiego sygnału.
     *
     * W prostych słowach:
     * Wygładza obraz 3-punktowym filtrem, odejmuje średnią i dzieli przez odchylenia,
     * żeby podobieństwo nie zależało od jasności sali, a wynik mówił, jak bardzo kształt
     * obrazu przypomina szablon.
     */
    float correlation(const LineFrame& filtered) const;

    std::array<float, kLineCameraPixels> pattern_{}; ///< Kopia szablonu wzorca (128 próbek).
    float    patternMean_ = 0.0f;       ///< Średnia wartość szablonu wzorca.
    float    patternNorm_ = 0.0f;       ///< Norma odchyleń szablonu wzorca (pierwiastek z sumy kwadratów).
    float    lastCorrelation_ = 0.0f;   ///< Ostatnio wyliczona korelacja wzorca.
    uint32_t startedAtMs_ = 0;          ///< Czas rozpoczęcia detekcji (blokada startowa) [ms].
    bool     started_ = false;          ///< `true`, gdy zapisano już czas startu detekcji.
    bool     active_ = false;           ///< `true`, gdy wzorzec był uznany za widoczny w poprzedniej klatce.
};

} // namespace kitty
