/**
 * @file PatternDetector.cpp
 * @brief Implementacja korelacyjnej detekcji wzorca na torze z szablonem 128 próbek.
 *
 * W prostych słowach:
 * Ten plik porównuje przefiltrowany obraz z kamery liniowej z zapisanym szablonem
 * specjalnego znaku na torze. Po wygładzeniu i normalizacji jasności liczy podobieństwo
 * kształtu (korelację Pearsona), pilnuje blokady startowej i zgłasza wzorzec tylko raz.
 */

#include "kitty/algorithms/PatternDetector.hpp"

#include <cmath>

namespace kitty {

namespace {

/// Korelacja jest akceptowana tylko wtedy, gdy oba sygnały są wyraźnie różne od płaskiej linii.
constexpr float kMinNorm = 1e-3f;

/// Domyślny 128-pikselowy szablon nagrany starą kamerą poziomą.
/// Do późniejszego dostrojenia: trzeba nagrać go ponownie dla nowego montażu kamer
/// (kamera pozioma i pionowa mogą potrzebować osobnych szablonów).
constexpr std::array<float, kLineCameraPixels> kDefaultPattern = {
    7,   8,   13,  11,  18,  19,  28,  32,  36,  37,  41,  39,  34,  30,  40,  55,  71,  75,  78,  79,  81,  80,
    84,  84,  89,  86,  88,  89,  89,  83,  68,  48,  36,  37,  37,  37,  38,  37,  40,  40,  41,  44,  44,  45,
    48,  47,  52,  51,  62,  78,  97,  105, 108, 105, 107, 107, 110, 108, 109, 108, 106, 111, 112, 108, 111, 100,
    91,  79,  78,  75,  79,  77,  80,  77,  79,  79,  82,  79,  83,  82,  84,  80,  82,  81,  84,  86,  98,  105,
    110, 105, 107, 104, 108, 105, 106, 103, 103, 100, 100, 96,  96,  93,  92,  80,  59,  40,  41,  50,  60,  58,
    58,  52,  52,  47,  44,  38,  37,  26,  20,  16,  14,  9,   10,  6,   8,   4,   0,   0};

} // namespace

/**
 * @brief Zwraca wbudowany domyślny szablon wzorca (128 próbek).
 * @return Stała referencja do tablicy domyślnego szablonu.
 */
const std::array<float, kLineCameraPixels>& PatternDetector::defaultTemplate() {
    return kDefaultPattern;
}

/**
 * @brief Konstruktor z wbudowanym domyślnym szablonem.
 *
 * W prostych słowach:
 * Deleguje konstrukcję do wersji z jawnym szablonem, przekazując `kDefaultPattern`.
 */
PatternDetector::PatternDetector() : PatternDetector(Template(kDefaultPattern)) {}

/**
 * @brief Konstruktor z własnym szablonem wzorca.
 * @param pattern Widok na 128 próbek szablonu wzorca.
 *
 * W prostych słowach:
 * Kopiuje szablon do wnętrza obiektu i od razu liczy jego średnią oraz normę odchyleń,
 * żeby późniejsze porównywanie obrazu z kamerą było szybsze.
 */
PatternDetector::PatternDetector(Template pattern) {
    float mean = 0.0f;
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        pattern_[i] = pattern[i];
        mean += pattern_[i];
    }
    mean /= static_cast<float>(kLineCameraPixels);

    float norm = 0.0f;
    for (float value : pattern_) {
        const float delta = value - mean;
        norm += delta * delta;
    }

    patternMean_ = mean;
    patternNorm_ = std::sqrt(norm);
}

/**
 * @brief Restartuje detekcję i blokadę startową od podanego czasu.
 * @param nowMs Aktualny czas systemowy [ms] — początek biegu.
 *
 * W prostych słowach:
 * Zapisuje czas startu, zeruje korelację i wyłącza aktywność wzorca, żeby przez
 * czas blokady startowej detekcja nie reagowała na linię startu.
 */
void PatternDetector::reset(uint32_t nowMs) {
    started_          = true;
    startedAtMs_      = nowMs;
    active_           = false;
    lastCorrelation_  = 0.0f;
}

/**
 * @brief Podaje jedną czasowo przefiltrowaną klatkę i sprawdza, czy pojawił się wzorzec.
 * @param filtered Przefiltrowana czasowo klatka 128 próbek.
 * @param crossings Liczba przejść ciemne<->jasne w bieżącej klatce.
 * @param nowMs Aktualny czas systemowy [ms].
 * @param params Referencja do wspólnej konfiguracji parametrów.
 * @return `true` jednorazowo na każde zdarzenie wzorca (zbocze: gdy korelacja i liczba przejść spełniają kryteria).
 *
 * W prostych słowach:
 * Przy pierwszym wywołaniu zapamiętuje czas startu. Przez `patternDetectTimeoutMs`
 * ignoruje obraz (blokada startowa). Potem liczy korelację i jeśli przekracza próg,
 * liczba przejść jest wystarczająca, a wzorzec nie był aktywny w poprzedniej klatce,
 * zgłasza zdarzenie. Dopóki wzorzec pozostaje widoczny, kolejnych zdarzeń nie ma.
 */
bool PatternDetector::update(const LineFrame& filtered, uint8_t crossings, uint32_t nowMs,
                             const Params& params) {
    if (!started_) {
        started_     = true;
        startedAtMs_ = nowMs;
    }

    // Blokada po starcie biegu: uniknięcie fałszywego stopu na linii startu.
    if (nowMs - startedAtMs_ < params.patternDetectTimeoutMs) {
        active_          = false;
        lastCorrelation_ = 0.0f;
        return false;
    }

    const float corr = correlation(filtered);
    lastCorrelation_ = corr;

    const bool match = patternNorm_ > kMinNorm &&
                       corr > params.patternCorrelationThreshold &&
                       crossings >= params.patternMinCrossings;

    // Wyzwalanie zboczem: jedno zdarzenie, gdy wzorzec się pojawi, żadne, gdy trwa.
    const bool event = match && !active_;
    active_          = match;
    return event;
}

/**
 * @brief Liczy znormalizowaną korelację Pearsona między klatką a szablonem wzorca.
 * @param filtered Przefiltrowana czasowo klatka 128 próbek.
 * @return Współczynnik korelacji z zakresu [-1, +1] lub `0` dla zbyt płaskiego sygnału.
 *
 * W prostych słowach:
 * Wygładza obraz 3-punktowym filtrem [1, 5, 1] / 7, wyznacza jego średnią i normę
 * odchyleń, a potem liczy iloczyn skalarny odchyleń obrazu i szablonu podzielony przez
 * iloczyn ich norm. Dzięki temu wynik nie zależy od jasności sali.
 */
float PatternDetector::correlation(const LineFrame& filtered) const {
    // Wygładzanie 3-punktowe [1, 5, 1] / 7 tłumi szum pojedynczych pikseli.
    std::array<float, kLineCameraPixels> smoothed{};
    smoothed[0] = static_cast<float>(filtered[0]);
    smoothed[kLineCameraPixels - 1] = static_cast<float>(filtered[kLineCameraPixels - 1]);
    for (std::size_t i = 1; i < kLineCameraPixels - 1; ++i) {
        smoothed[i] = (static_cast<float>(filtered[i - 1]) + 5.0f * static_cast<float>(filtered[i]) +
                       static_cast<float>(filtered[i + 1])) /
                      7.0f;
    }

    float mean = 0.0f;
    for (float value : smoothed) mean += value;
    mean /= static_cast<float>(kLineCameraPixels);

    float norm = 0.0f;
    for (float value : smoothed) {
        const float delta = value - mean;
        norm += delta * delta;
    }
    norm = std::sqrt(norm);
    if (norm < kMinNorm || patternNorm_ < kMinNorm) return 0.0f;

    // Znormalizowana korelacja Pearsona w zakresie [-1, +1].
    float dot = 0.0f;
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        dot += (smoothed[i] - mean) * (pattern_[i] - patternMean_);
    }
    return dot / (norm * patternNorm_);
}

} // namespace kitty
