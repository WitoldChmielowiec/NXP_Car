/**
 * @file AlgoTests.cpp
 * @brief Testy jednostkowe algorytmów jazdy — PID, śledzenie linii, wzorzec, fuzja kamer, zatrzymanie i sterowanie.
 *
 * W prostych słowach:
 * Sprawdzają, czy „mózg” autka podejmuje właściwe decyzje: czy regulator PID poprawnie liczy
 * i ogranicza moc, czy śledzenie linii i fuzja kamer wyznaczają pozycję, czy detektor wzorca
 * i sekwencja zatrzymania działają zgodnie z założeniami. Wszystko na sztucznych danych, bez sprzętu.
 */

#include "TestFramework.hpp"

#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/DriveController.hpp"
#include "kitty/algorithms/LineTracker.hpp"
#include "kitty/algorithms/ObstacleStopper.hpp"
#include "kitty/algorithms/PatternDetector.hpp"
#include "kitty/algorithms/Pid.hpp"
#include "kitty/hal/IUltrasonic.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>

using namespace kitty;

namespace {

/**
 * @brief Tworzy klatkę toru z dwiema ciemnymi liniami na jasnym tle.
 * @param leftStart Początkowy indeks lewej linii (domyślnie 28).
 * @param rightStart Początkowy indeks prawej linii (domyślnie 96).
 * @return Klatka `LineFrame` z liniami o szerokości 5 pikseli.
 *
 * W prostych słowach:
 * Rysuje prosty obrazek toru używany przez testy śledzenia linii i fuzji kamer.
 */
LineFrame makeTrackFrame(std::size_t leftStart = 28, std::size_t rightStart = 96) {
    LineFrame f{};
    for (auto& v : f) v = 800;
    for (std::size_t i = 0; i < 5; ++i) {
        f[leftStart + i]  = 100;
        f[rightStart + i] = 100;
    }
    return f;
}

/**
 * @brief Tworzy szablon wzorca z naprzemiennych bloków jasnych i ciemnych.
 * @return Tablica 128 wartości jasności wzorca.
 *
 * W prostych słowach:
 * Generuje sztuczny znak stopu (pasy naprzemiennie co 8 pikseli), żeby testować detektor wzorca.
 */
std::array<float, kLineCameraPixels> makeBlockTemplate() {
    std::array<float, kLineCameraPixels> t{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        t[i] = ((i / 8) % 2 == 0) ? 200.0f : 800.0f;
    }
    return t;
}

/**
 * @brief Zamienia szablon zmiennoprzecinkowy na klatkę kamery.
 * @param t Szablon jasności (128 wartości).
 * @return Klatka `LineFrame` z wartościami rzutowanymi na `uint16_t`.
 */
LineFrame frameFromTemplate(const std::array<float, kLineCameraPixels>& t) {
    LineFrame f{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        f[i] = static_cast<uint16_t>(t[i]);
    }
    return f;
}

} // namespace

// ---------------------------------------------------------------------------
// PID
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza ograniczanie wyjścia regulatora PID do ±1 i zwracanie zapisanych nastaw.
 *
 * W prostych słowach:
 * Przy dużym błędzie wyjście PID musi zostać przycięte do zakresu [-1, 1],
 * a gettery Kp/Ki/Kd powinny zwracać wartości podane w konstruktorze.
 */
TEST_CASE(pid_output_is_clamped_and_symmetric) {
    Pid pid(2.0f, 0.5f, 0.1f, 1.0f);
    CHECK_NEAR(pid.calculate(1.0f, 0.0f), 1.0f, 1e-6f); // 2.0*1 + 0.5*1 = 2.5 -> ograniczenie do 1
    pid.reset();
    CHECK_NEAR(pid.calculate(0.0f, 1.0f), -1.0f, 1e-6f);
    CHECK_NEAR(pid.kp(), 2.0f, 1e-6f);
    CHECK_NEAR(pid.ki(), 0.5f, 1e-6f);
    CHECK_NEAR(pid.kd(), 0.1f, 1e-6f);
}

/**
 * @brief Sprawdza, że regulator PID doprowadza prosty obiekt inercyjny pierwszego rzędu do wartości zadanej.
 */
TEST_CASE(pid_converges_on_a_first_order_plant) {
    Pid pid(0.8f, 0.4f, 0.0f, 2.0f);
    float value = 0.0f;
    for (int i = 0; i < 200; ++i) {
        const float u = pid.calculate(1.0f, value);
        value += 0.1f * (u - value);
    }
    CHECK_NEAR(value, 1.0f, 0.02f);
}

// ---------------------------------------------------------------------------
// LineTracker
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza wyznaczanie pozycji, krawędzi, jasności i liczby przejść dla wyśrodkowanego toru.
 *
 * W prostych słowach:
 * Gdy dwie linie są symetrycznie względem środka obrazu, pozycja powinna być bliska zeru,
 * a krawędzie i liczba przejść jasno-ciemnych muszą odpowiadać narysowanemu wzorowi.
 */
TEST_CASE(line_tracker_centred_track) {
    Params params;
    LineTracker tracker(params, CameraSlot::A);
    const float pos = tracker.process(makeTrackFrame(28, 96), 0);

    const auto& snap = tracker.snapshot();
    CHECK(snap.valid);
    CHECK_NEAR(snap.position, 0.0f, 0.5f);
    CHECK_NEAR(pos, 1.7f, 0.01f); // surowe 0 + domyślny lineOffset[0]
    CHECK_EQ(snap.leftEdge, 96u);
    CHECK_EQ(snap.rightEdge, 32u);
    CHECK(snap.brightness > 700u);
    CHECK_EQ(snap.crossings, 4u); // dwa przejścia (jasny->ciemny, ciemny->jasny) na linię
}

/**
 * @brief Sprawdza śledzenie przesuniętego toru, wygładzanie EMA oraz reset stanu trackera.
 */
TEST_CASE(line_tracker_tracks_shifted_track) {
    Params params;
    LineTracker tracker(params, CameraSlot::A);
    (void)tracker.process(makeTrackFrame(28, 96), 0);

    const float pos = tracker.process(makeTrackFrame(44, 112), 10);
    CHECK_NEAR(tracker.snapshot().position, 16.0f, 0.5f);
    // EMA alpha 0.7 od 1.7 w stronę 17.7 -> 12.9
    CHECK_NEAR(pos, 12.9f, 0.2f);

    tracker.reset();
    CHECK(!tracker.snapshot().valid);
}

/**
 * @brief Sprawdza zliczanie dużej liczby przejść i średnią jasność dla obrazu w paski.
 */
TEST_CASE(line_tracker_counts_crossings) {
    Params params;
    params.frameFilterAlpha = 1.0f; // brak mieszania czasowego w tym teście
    LineTracker tracker(params, CameraSlot::A);

    LineFrame stripes{};
    for (std::size_t i = 0; i < kLineCameraPixels; ++i) {
        stripes[i] = ((i / 8) % 2 == 0) ? 100 : 800;
    }
    (void)tracker.process(stripes, 0);
    CHECK(tracker.snapshot().crossings >= 10);
    CHECK(tracker.snapshot().brightness >= 400u);
}

// ---------------------------------------------------------------------------
// PatternDetector
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza dopasowanie szablonu wzorca oraz wyzwalanie jednokrotne (edge-triggered).
 *
 * W prostych słowach:
 * Gdy wzorzec pojawi się w kadrze, detektor zgłasza zdarzenie tylko raz; po zniknięciu
 * i ponownym pojawieniu się wzorca zdarzenie pojawia się od nowa.
 */
TEST_CASE(pattern_detector_matches_template_and_is_edge_triggered) {
    const auto tmpl = makeBlockTemplate();
    const LineFrame frame = frameFromTemplate(tmpl);

    PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
    Params params;
    params.patternDetectTimeoutMs = 0;

    detector.reset(0);
    CHECK(detector.update(frame, 6, 0, params));
    CHECK(detector.lastCorrelation() > 0.9f);
    CHECK(detector.isActive());

    // Ten sam obraz ponownie: brak drugiego zdarzenia, dopóki wzorzec pozostaje widoczny.
    CHECK(!detector.update(frame, 6, 10, params));

    // Wzorzec znika -> aktywność gaśnie; wzorzec wraca -> nowe zdarzenie.
    LineFrame flat{};
    flat.fill(500);
    CHECK(!detector.update(flat, 0, 20, params));
    CHECK(!detector.isActive());
    CHECK(detector.update(frame, 6, 30, params));
}

/**
 * @brief Sprawdza wymagania detektora wzorca: minimalną liczbę przejść, okno wygaszenia po starcie i dopasowanie kształtu.
 */
TEST_CASE(pattern_detector_requires_crossings_blackout_and_matching_shape) {
    const auto tmpl = makeBlockTemplate();
    const LineFrame frame = frameFromTemplate(tmpl);
    Params params;

    // Za mało przejść (domyślne minimum to 5); minimum można stroić w Params.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 0;
        params.patternMinCrossings    = 5;
        detector.reset(0);
        CHECK(!detector.update(frame, 4, 0, params));
        CHECK(detector.lastCorrelation() > 0.9f);

        params.patternMinCrossings = 4;
        CHECK(detector.update(frame, 4, 0, params));
        params.patternMinCrossings = 5;
    }

    // Okno wygaszenia bezpośrednio po starcie.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 100;
        detector.reset(0);
        CHECK(!detector.update(frame, 6, 50, params));
        CHECK(detector.lastCorrelation() == 0.0f);
        CHECK(detector.update(frame, 6, 100, params));
    }

    // Płaski obraz ma zerową korelację i nigdy nie wyzwala zdarzenia.
    {
        PatternDetector detector{std::span<const float, kLineCameraPixels>(tmpl)};
        params.patternDetectTimeoutMs = 0;
        detector.reset(0);
        LineFrame flat{};
        flat.fill(600);
        CHECK(!detector.update(flat, 10, 0, params));
        CHECK(detector.lastCorrelation() == 0.0f);
    }

    // Domyślny szablon ma 128 próbek i można zbudować domyślny detektor.
    CHECK_EQ(PatternDetector::defaultTemplate().size(), kLineCameraPixels);
    PatternDetector defaultDetector;
    params.patternDetectTimeoutMs = 0;
    defaultDetector.reset(0);
    const LineFrame defaultFrame = frameFromTemplate(PatternDetector::defaultTemplate());
    CHECK(defaultDetector.update(defaultFrame, 8, 0, params));
    CHECK(defaultDetector.lastCorrelation() > 0.9f);
}

// ---------------------------------------------------------------------------
// CameraFusion
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza, że fuzja kamer używa kamery horyzontalnej do śledzenia i osobno aktualizuje migawkę drugiej kamery.
 */
TEST_CASE(camera_fusion_uses_horizontal_camera_for_tracking) {
    Params params;
    CameraFusion fusion(params);
    fusion.reset(0);

    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 0);
    FusionOutput out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK(out.horizontalFresh);
    CHECK(!out.verticalFresh);
    CHECK_NEAR(out.trackPosition, 1.7f, 0.05f);
    CHECK(fusion.snapshot(CameraSlot::A).valid);
    CHECK(!fusion.snapshot(CameraSlot::B).valid);

    // Klatka z kamery pionowej zasila jej własną migawkę, ale nie zastępuje źródła skrętu.
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 10);
    out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK(out.verticalFresh);
    CHECK(fusion.snapshot(CameraSlot::B).valid);
    CHECK_NEAR(out.trackPosition, 1.7f, 0.05f); // nadal kamera A

    // Flagi świeżości są jednorazowe.
    out = fusion.takeOutput();
    CHECK(!out.horizontalFresh);
    CHECK(!out.verticalFresh);
}

/**
 * @brief Sprawdza zamianę ról kamer (osie), wyłączanie kamer i obsługę nieznanej osi.
 */
TEST_CASE(camera_fusion_honours_swapped_roles_and_disabled_cameras) {
    Params params;
    params.cameraAxis[0] = CameraAxis::Vertical;
    params.cameraAxis[1] = CameraAxis::Horizontal;
    CameraFusion fusion(params);
    fusion.reset(0);

    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 0);
    fusion.takeOutput();
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 10);
    FusionOutput out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK_NEAR(out.rawPosition, 16.0f, 0.5f); // teraz śledzi kamera B

    params.cameraEnabled[1] = false;
    fusion.reset(0);
    fusion.submit(CameraSlot::B, makeTrackFrame(44, 112), 20);
    CHECK(!fusion.snapshot(CameraSlot::B).valid);
    fusion.reset(0);
    params.cameraAxis[0] = CameraAxis::Unknown;
    params.cameraEnabled[0] = true;
    fusion.submit(CameraSlot::A, makeTrackFrame(28, 96), 30);
    out = fusion.takeOutput();
    CHECK(out.hasTrack);
    CHECK_NEAR(out.rawPosition, 0.0f, 0.5f);
}

// ---------------------------------------------------------------------------
// ObstacleStopper
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza dwuetapowe zatrzymanie bez czujnika odległości: zwalnianie, czołganie i końcowy stop po timeoucie.
 */
TEST_CASE(obstacle_stopper_two_stage_without_sensor) {
    Params params;
    ObstacleStopper stopper(params);
    CHECK(stopper.stage() == ObstacleStopper::Stage::Inactive);
    CHECK(!stopper.isActive());

    stopper.trigger(1000);
    CHECK(stopper.stage() == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.isActive());

    CHECK(stopper.update(IUltrasonic::kNoEcho, 1500) == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 1800) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 3000) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(IUltrasonic::kNoEcho, 4801) == ObstacleStopper::Stage::Stopped);
    CHECK(stopper.isStopped());
    CHECK(!stopper.isActive());

    // Stan Stopped jest końcowy aż do reset(); trigger() nie uruchamia go ponownie.
    stopper.trigger(5000);
    CHECK(stopper.update(5000, 5100) == ObstacleStopper::Stage::Stopped);
    stopper.reset();
    CHECK(stopper.stage() == ObstacleStopper::Stage::Inactive);
}

/**
 * @brief Sprawdza zatrzymanie na podstawie odległości z czujnika w etapach zwalniania i czołgania.
 */
TEST_CASE(obstacle_stopper_stops_on_distance) {
    Params params;
    ObstacleStopper stopper(params);

    // Bliska przeszkoda w trakcie etapu Slowing przeskakuje od razu do Stopped.
    stopper.trigger(0);
    CHECK(stopper.update(100, 10) == ObstacleStopper::Stage::Stopped);
    stopper.reset();

    // Daleka przeszkoda w trakcie Slowing, potem zbliżanie w trakcie Creeping.
    stopper.trigger(0);
    CHECK(stopper.update(800, 100) == ObstacleStopper::Stage::Slowing);
    CHECK(stopper.update(800, params.slowdownMs) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(300, params.slowdownMs + 10) == ObstacleStopper::Stage::Creeping);
    CHECK(stopper.update(params.stopDistanceMm, params.slowdownMs + 20) ==
          ObstacleStopper::Stage::Stopped);
}

// ---------------------------------------------------------------------------
// DriveController
// ---------------------------------------------------------------------------
/**
 * @brief Sprawdza sterowanie skrętem, narastanie gazu (ramp), zwalnianie w zakrętach i zerowanie gazu bez kamery.
 */
TEST_CASE(drive_controller_steering_throttle_and_ramp) {
    Params params;
    DriveController drive(params);
    drive.reset(0);

    FusionOutput fusion{};
    fusion.hasTrack         = true;
    fusion.trackPosition    = 0.0f;
    fusion.patternDetected  = false;

    // Ramp: maksymalnie 0.1 s narastania na krok -> 2.0 * 0.1 = 0.2 kroku gazu.
    auto out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK_NEAR(out.throttle, 0.2f, 1e-4f);
    CHECK_NEAR(out.steering, 0.0f, 1e-4f);
    out = drive.update(fusion, IUltrasonic::kNoEcho, 200);
    CHECK_NEAR(out.throttle, 0.4f, 1e-4f);
    for (int i = 0; i < 10; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 300 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.targetThrottle, 1e-4f);

    // Skręcanie: position / servoDivider ze znakiem minus.
    fusion.trackPosition = 9.5f;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 1500);
    CHECK_NEAR(out.steering, -0.5f, 1e-4f);

    // Zwolnienie w zakręcie: współczynnik = 1 - |pos| * cornerSpeedGain, ograniczony.
    fusion.trackPosition = 50.0f; // współczynnik 1 - 0.6 = 0.4 -> ograniczony do 0.55
    for (int i = 0; i < 20; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 1600 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.targetThrottle * params.minCornerFactor, 1e-3f);
    CHECK_NEAR(out.steering, std::clamp(-50.0f / params.servoDivider, -1.0f, 1.0f), 1e-4f);

    // Brak danych z kamery -> gaz narasta do zera, nie jedź na oślep.
    fusion.hasTrack = false;
    for (int i = 0; i < 30; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 4000 + i * 100);
    }
    CHECK_NEAR(out.throttle, 0.0f, 1e-4f);
}

/**
 * @brief Sprawdza, że wykrycie wzorca uruchamia sekwencję zatrzymania i że można ją wyłączyć parametrem.
 */
TEST_CASE(drive_controller_pattern_triggers_stop_sequence) {
    Params params;
    DriveController drive(params);
    drive.reset(0);

    FusionOutput fusion{};
    fusion.hasTrack        = true;
    fusion.trackPosition   = 0.0f;
    fusion.patternDetected = true;

    // Zdarzenie wzorca -> Slowing, docelowy gaz = creepThrottle.
    auto out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Slowing);
    CHECK(!out.stopped);
    for (int i = 0; i < 10; ++i) {
        out = drive.update(fusion, IUltrasonic::kNoEcho, 200 + i * 100);
    }
    CHECK_NEAR(out.throttle, params.creepThrottle, 1e-3f);

    // Po slowdownMs -> Creeping.
    fusion.patternDetected = false;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 100 + params.slowdownMs);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Creeping);

    // Przeszkoda w granicach stopDistanceMm -> Stopped, gaz 0, skręt wyśrodkowany.
    fusion.trackPosition = 10.0f;
    out = drive.update(fusion, 100, 100 + params.slowdownMs + 10);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Stopped);
    CHECK(out.stopped);
    CHECK_NEAR(out.throttle, 0.0f, 1e-6f);
    CHECK_NEAR(out.steering, 0.0f, 1e-6f);

    // patternStopEnabled = false ignoruje zdarzenia wzorca.
    params.patternStopEnabled = false;
    drive.reset(0);
    fusion.patternDetected = true;
    out = drive.update(fusion, IUltrasonic::kNoEcho, 100);
    CHECK(drive.stopper().stage() == ObstacleStopper::Stage::Inactive);
    CHECK(out.throttle > 0.0f);
}
