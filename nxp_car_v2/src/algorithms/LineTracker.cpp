/**
 * @file LineTracker.cpp
 * @brief Implementacja wyznaczania pozycji toru, filtrowania klatki i zliczania przejść dla jednej kamery.
 *
 * W prostych słowach:
 * Ten plik zamienia surową klatkę 128 pomiarów jasności z kamery liniowej na informację,
 * gdzie jest środek toru. Liczy jasność, szuka ciemnych krawędzi linii, wygładza pozycję
 * i klatkę w czasie oraz zlicza przejścia ciemne/jasne potrzebne do detekcji wzorca.
 */

#include "kitty/algorithms/LineTracker.hpp"

#include <algorithm>

namespace kitty {

/**
 * @brief Konstruktor trackera kamery.
 * @param params Referencja do wspólnej konfiguracji parametrów.
 * @param slot Numer kanału kamery (`CameraSlot::A` lub `CameraSlot::B`).
 *
 * W prostych słowach:
 * Podłącza ustawienia, zapamiętuje kamerę i od razu zeruje stan początkowy.
 */
LineTracker::LineTracker(const Params& params, CameraSlot slot)
    : params_(params), slot_(slot) {
    reset();
}

/**
 * @brief Czyści filtry, historię krawędzi i znaczniki poprzednich klatek.
 *
 * W prostych słowach:
 * Ustawia krawędzie na skrajne wartości, zeruje filtr klatki i pozycji oraz czyści
 * średnią jasność, żeby tracker zaczynał jak zupełnie nowy.
 */
void LineTracker::reset() {
    snapshot_ = Snapshot{};
    snapshot_.leftEdge  = static_cast<uint32_t>(kLineCameraPixels - 1);
    snapshot_.rightEdge = 0;
    filtered_.fill(0);
    centerPixel_       = static_cast<float>(kLineCameraPixels) / 2.0f;
    filteredPosition_  = 0.0f;
    brightnessMean_    = 0;
    hasFiltered_       = false;
    hasPosition_       = false;
}

/**
 * @brief Przetwarza jedną surową klatkę i zwraca przefiltrowaną pozycję toru.
 * @param raw Surowa klatka 128 próbek jasności z kamery liniowej.
 * @param nowMs Aktualny czas systemowy [ms] (na razie nieużywany).
 * @return Pozycja toru po filtrze EMA i z uwzględnieniem offsetu montażowego kamery.
 *
 * W prostych słowach:
 * Krok po kroku: liczy średnią jasność klatki i jej długookresową średnią, szuka
 * ciemnych krawędzi linii po obu stronach poprzedniego środka, wyznacza środek toru,
 * wygładza pozycję z uwzględnieniem offsetu kamery, filtruje całą klatkę i zlicza przejścia.
 */
float LineTracker::process(const LineFrame& raw, uint32_t nowMs) {
    (void)nowMs;

    // 1. Średnia jasność klatki: adaptacyjny próg między linią toru a podłożem.
    uint32_t brightness = 0;
    for (uint16_t sample : raw) brightness += sample;
    brightness /= static_cast<uint32_t>(kLineCameraPixels);
    snapshot_.brightness = brightness;

    // 2. Długookresowa średnia jasności (filtr EMA), stabilniejsza niż pojedyncza klatka.
    if (brightnessMean_ == 0) brightnessMean_ = brightness;
    brightnessMean_ = static_cast<uint32_t>(
        static_cast<float>(brightnessMean_) * (1.0f - params_.brightnessMeanAlpha) +
        static_cast<float>(brightness) * params_.brightnessMeanAlpha);
    snapshot_.brightnessMean = brightnessMean_;

    // 3. Szukanie wewnętrznej krawędzi ciemnej linii po każdej stronie poprzedniego środka.
    //    Skanowanie zaczyna się od poprzedniego środka +/- margines i idzie na zewnątrz;
    //    pierwszy ciemny piksel to granica toru. Gdy po danej stronie nie ma ciemnego
    //    piksela, zostaje zapamiętana poprzednia krawędź.
    const float threshold = static_cast<float>(brightness);
    const int   mid       = static_cast<int>(centerPixel_);
    uint32_t    leftEdge  = snapshot_.leftEdge;
    uint32_t    rightEdge = snapshot_.rightEdge;

    for (int i = mid + kSearchOffset + 1; i < static_cast<int>(kLineCameraPixels); ++i) {
        if (raw[static_cast<std::size_t>(i)] < threshold) {
            leftEdge = static_cast<uint32_t>(i);
            break;
        }
    }
    for (int i = mid - kSearchOffset - 1; i >= 0; --i) {
        if (raw[static_cast<std::size_t>(i)] < threshold) {
            rightEdge = static_cast<uint32_t>(i);
            break;
        }
    }
    snapshot_.leftEdge  = leftEdge;
    snapshot_.rightEdge = rightEdge;

    // 4. Środek między obiema wewnętrznymi krawędziami, wyrażony względem środka kadru.
    const float centre = (static_cast<float>(leftEdge) + static_cast<float>(rightEdge)) * 0.5f;
    centerPixel_       = centre;
    snapshot_.position = centre - static_cast<float>(kLineCameraPixels) * 0.5f;
    snapshot_.valid    = true;

    // 5. Filtr EMA pozycji + offset montażowy konkretnej kamery.
    const std::size_t cam = cameraIndex(slot_);
    const float target    = snapshot_.position + params_.lineOffset[cam];
    if (!hasPosition_) {
        filteredPosition_ = target;
        hasPosition_      = true;
    } else {
        filteredPosition_ = filteredPosition_ * (1.0f - params_.lineFilterAlpha) +
                            target * params_.lineFilterAlpha;
    }
    snapshot_.filteredPosition = filteredPosition_;

    // 6. Filtr czasowy piksel po pikselu i zliczanie przejść ciemne<->jasne.
    applyFrameFilter(raw);
    findCrossings();

    return filteredPosition_;
}

/**
 * @brief Filtruje czasowo każdy piksel klatki filtrem EMA.
 * @param raw Surowa klatka 128 próbek jasności.
 *
 * W prostych słowach:
 * Przy pierwszej klatce po prostu ją zapamiętuje, a w kolejnych miesza ją z poprzednią
 * przefiltrowaną klatką, żeby wygładzić migotanie pojedynczych pikseli.
 */
void LineTracker::applyFrameFilter(const LineFrame& raw) {
    const float alpha = params_.frameFilterAlpha;
    if (!hasFiltered_) {
        filtered_    = raw;
        hasFiltered_ = true;
        return;
    }
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        const float value =
            static_cast<float>(filtered_[i]) * (1.0f - alpha) +
            static_cast<float>(raw[i]) * alpha;
        filtered_[i] = static_cast<uint16_t>(value);
    }
}

/**
 * @brief Zlicza stabilne przejścia ciemne<->jasne w przefiltrowanej klatce.
 *
 * W prostych słowach:
 * Przechodzi po pikselach z pominięciem marginesu `crossingsCut` po bokach i zlicza
 * miejsca, gdzie dwie kolejne próbki są ciemniejsze od progu, a dwie następne jaśniejsze
 * (albo odwrotnie). Wymóg 2+2 próbek chroni przed przypadkowym szumem.
 */
void LineTracker::findCrossings() {
    uint8_t     crossings = 0;
    const float threshold =
        static_cast<float>(brightnessMean_) * params_.crossingsBrightnessMultiplier;
    const std::size_t cut = params_.crossingsCut;

    if (kLineCameraPixels > 4 + 2 * cut) {
        for (std::size_t i = 1 + cut; i < kLineCameraPixels - 3 - cut; ++i) {
            const bool c0 = filtered_[i - 1] < threshold;
            const bool c1 = filtered_[i] < threshold;
            const bool c2 = filtered_[i + 1] < threshold;
            const bool c3 = filtered_[i + 2] < threshold;

            // Dwie ciemne próbki, po których następują dwie jasne, albo odwrotnie.
            if ((c0 && c1 && !c2 && !c3) || (!c0 && !c1 && c2 && c3)) {
                ++crossings;
            }
        }
    }
    snapshot_.crossings = crossings;
}

} // namespace kitty
