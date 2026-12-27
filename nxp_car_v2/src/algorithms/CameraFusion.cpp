/**
 * @file CameraFusion.cpp
 * @brief Implementacja łączenia danych z obu kamer liniowych w jeden wynik sterowania.
 *
 * W prostych słowach:
 * Ten plik prowadzi dwa niezależne kanały kamer (śledzenie toru i szukanie wzorca)
 * oraz wybiera, z której kamery sterownik ma brać pozycję toru. Wszystkie zdarzenia
 * wzorca i informacje o świeżych klatkach trafiają do wspólnej struktury `FusionOutput`.
 */

#include "kitty/algorithms/CameraFusion.hpp"

namespace kitty {

/**
 * @brief Konstruktor koordynatora kamer.
 * @param params Referencja do wspólnej konfiguracji parametrów.
 *
 * W prostych słowach:
 * Podłącza wspólne ustawienia i inicjalizuje oba kanały kamer (A i B).
 */
CameraFusion::CameraFusion(const Params& params)
    : params_(params),
      channelA_(params, CameraSlot::A),
      channelB_(params, CameraSlot::B) {}

/**
 * @brief Wybiera kanał odpowiadający podanemu slotowi kamery.
 * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
 * @return Referencja do wybranego kanału.
 */
CameraFusion::Channel& CameraFusion::channel(CameraSlot slot) {
    return slot == CameraSlot::A ? channelA_ : channelB_;
}

/**
 * @brief Stała wersja wyboru kanału odpowiadającego podanemu slotowi kamery.
 * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
 * @return Stała referencja do wybranego kanału.
 */
const CameraFusion::Channel& CameraFusion::channel(CameraSlot slot) const {
    return slot == CameraSlot::A ? channelA_ : channelB_;
}

/**
 * @brief Zeruje filtry, detektory i flagi obu kamer przed nowym przejazdem.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Resetuje oba trackery linii i detektory wzorca oraz czyści jednorazowe flagi
 * i bieżący wynik połączony, żeby nowy bieg zaczynał się od czystego stanu.
 */
void CameraFusion::reset(uint32_t nowMs) {
    for (Channel* ch : {&channelA_, &channelB_}) {
        ch->tracker.reset();
        ch->detector.reset(nowMs);
        ch->fresh        = false;
        ch->freshPattern = false;
    }
    output_ = FusionOutput{};
}

/**
 * @brief Podaje nową klatkę dla wskazanego kanału kamery i odświeża wynik połączony.
 * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
 * @param raw Surowa klatka 128 próbek z kamery liniowej.
 * @param nowMs Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Pomija kamerę wyłączoną w ustawieniach. Dla włączonej przetwarza linię toru,
 * sprawdza wzorzec na przefiltrowanej klatce, zapamiętuje świeże zdarzenia i przelicza wynik.
 */
void CameraFusion::submit(CameraSlot slot, const LineFrame& raw, uint32_t nowMs) {
    const std::size_t idx = cameraIndex(slot);
    if (!params_.cameraEnabled[idx]) return;

    Channel& ch = channel(slot);
    ch.tracker.process(raw, nowMs);
    const bool event = ch.detector.update(ch.tracker.filteredFrame(),
                                          ch.tracker.snapshot().crossings, nowMs, params_);
    ch.fresh = true;
    if (event) ch.freshPattern = true;

    refreshOutput();
}

/**
 * @brief Przelicza wynik połączony na podstawie stanu obu kanałów i ról kamer z ustawień.
 *
 * W prostych słowach:
 * Wybiera preferowaną kamerę (najpierw poziomą, potem drugą włączoną), przepisuje jej
 * pozycję toru, surową pozycję, przejścia i korelację. Zdarzenia wzorca zbiera z każdej
 * włączonej kamery, a flagi nowych klatek przyporządkowuje do osi poziomej lub pionowej.
 */
void CameraFusion::refreshOutput() {
    const auto usable = [this](const Channel& ch, std::size_t idx) {
        return params_.cameraEnabled[idx] && ch.tracker.snapshot().valid;
    };

    // Preferowany tracker: najpierw kamera pozioma, w przeciwnym razie druga włączona.
    Channel* primary = nullptr;
    const bool aUsable = usable(channelA_, 0);
    const bool bUsable = usable(channelB_, 1);

    if (aUsable && params_.cameraAxis[0] == CameraAxis::Horizontal) {
        primary = &channelA_;
    } else if (bUsable && params_.cameraAxis[1] == CameraAxis::Horizontal) {
        primary = &channelB_;
    } else if (aUsable) {
        primary = &channelA_;
    } else if (bUsable) {
        primary = &channelB_;
    }

    FusionOutput out{};
    if (primary != nullptr) {
        const LineTracker::Snapshot& snap = primary->tracker.snapshot();
        out.hasTrack        = true;
        out.trackPosition   = snap.filteredPosition;
        out.rawPosition     = snap.position;
        out.crossings       = snap.crossings;
        out.correlation     = primary->detector.lastCorrelation();
    }

    // Detekcja wzorca działa na każdej włączonej kamerze; liczy się dowolne zdarzenie.
    if (params_.cameraEnabled[0] && channelA_.freshPattern) out.patternDetected = true;
    if (params_.cameraEnabled[1] && channelB_.freshPattern) out.patternDetected = true;

    if (channelA_.fresh) {
        if (params_.cameraAxis[0] == CameraAxis::Horizontal) out.horizontalFresh = true;
        if (params_.cameraAxis[0] == CameraAxis::Vertical) out.verticalFresh = true;
    }
    if (channelB_.fresh) {
        if (params_.cameraAxis[1] == CameraAxis::Horizontal) out.horizontalFresh = true;
        if (params_.cameraAxis[1] == CameraAxis::Vertical) out.verticalFresh = true;
    }

    output_ = out;
}

/**
 * @brief Zwraca najnowszy połączony wynik i zeruje jednorazowe flagi nowych klatek oraz wzorca.
 * @return Kopia bieżącego `FusionOutput` z bieżącego cyklu.
 *
 * W prostych słowach:
 * Oddaje zgromadzony raport i czyści znaczniki nowych klatek oraz wzorca, żeby
 * w następnym cyklu nie zostały zgłoszone ponownie. Ostatnia pozycja toru pozostaje dostępna.
 */
FusionOutput CameraFusion::takeOutput() {
    FusionOutput out = output_;

    // Zerowanie flag jednorazowych; ostatnia pozycja toru pozostaje dostępna.
    channelA_.fresh        = false;
    channelA_.freshPattern = false;
    channelB_.fresh        = false;
    channelB_.freshPattern = false;
    output_.patternDetected = false;
    output_.horizontalFresh = false;
    output_.verticalFresh   = false;

    return out;
}

/**
 * @brief Zwraca ostatni przetworzony zrzut stanu wybranej kamery.
 * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
 * @return Referencja do stałego zrzutu `LineTracker::Snapshot`.
 */
const LineTracker::Snapshot& CameraFusion::snapshot(CameraSlot slot) const {
    return channel(slot).tracker.snapshot();
}

/**
 * @brief Zwraca ostatnią korelację wzorca dla wybranej kamery.
 * @param slot Kanał kamery (`CameraSlot::A` lub `CameraSlot::B`).
 * @return Ostatnia wartość korelacji wzorca z tej kamery.
 */
float CameraFusion::correlation(CameraSlot slot) const {
    return channel(slot).detector.lastCorrelation();
}

} // namespace kitty
