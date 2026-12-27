/**
 * @file ObstacleStopper.cpp
 * @brief Implementacja dwuetapowej sekwencji zatrzymania po wzorcu i przed przeszkodą.
 *
 * W prostych słowach:
 * Ten plik prowadzi maszynę stanów hamowania: po wzorcu najpierw odczekuje czas
 * zwalniania, potem pozwala wolno podjechać do przeszkody, a gdy czujnik zgłosi
 * odpowiednio małą odległość albo minie limit czasu, przechodzi w końcowy stop.
 */

#include "kitty/algorithms/ObstacleStopper.hpp"

#include "kitty/hal/IUltrasonic.hpp"

namespace kitty {

/**
 * @brief Konstruktor mechanizmu zatrzymania.
 * @param params Referencja do wspólnej konfiguracji parametrów.
 *
 * W prostych słowach:
 * Podłącza wspólne ustawienia; mechanizm startuje w stanie `Inactive`.
 */
ObstacleStopper::ObstacleStopper(const Params& params) : params_(params) {}

/**
 * @brief Zeruje stan maszyny do stanu `Inactive` i czyści znaczniki czasu.
 *
 * W prostych słowach:
 * Przygotowuje hamowanie do nowego przejazdu, zapominając o poprzednim zatrzymaniu.
 */
void ObstacleStopper::reset() {
    stage_         = Stage::Inactive;
    triggeredAtMs_ = 0;
    creepingAtMs_  = 0;
}

/**
 * @brief Uruchamia sekwencję zatrzymania, jeśli jesteśmy w stanie `Inactive`.
 * @param nowMs Aktualny czas systemowy [ms] — moment rozpoczęcia zwalniania.
 *
 * W prostych słowach:
 * Zapisuje czas zobaczenia wzorca i przechodzi do etapu `Slowing`;
 * wywołania w trakcie już trwającego zatrzymania nic nie zmieniają.
 */
void ObstacleStopper::trigger(uint32_t nowMs) {
    if (stage_ == Stage::Inactive) {
        stage_         = Stage::Slowing;
        triggeredAtMs_ = nowMs;
    }
}

/**
 * @brief Posuwa maszynę stanów o krok i zwraca aktualny etap.
 * @param distanceMm Aktualna odległość do przeszkody [mm] (`IUltrasonic::kNoEcho`, gdy brak echa).
 * @param nowMs Aktualny czas systemowy [ms].
 * @return Aktualny etap po aktualizacji.
 *
 * W prostych słowach:
 * W etapie zwalniania czeka `slowdownMs` (chyba że przeszkoda już jest bliżej niż
 * `stopDistanceMm`), potem przechodzi do powolnego dojazdu. W tym etapie zatrzymuje
 * auto przy przeszkodzie albo po upływie `creepTimeoutMs`.
 */
ObstacleStopper::Stage ObstacleStopper::update(uint16_t distanceMm, uint32_t nowMs) {
    const bool hasEcho = distanceMm != IUltrasonic::kNoEcho;

    switch (stage_) {
        case Stage::Inactive:
        case Stage::Stopped:
            return stage_;

        case Stage::Slowing:
            if (hasEcho && distanceMm <= params_.stopDistanceMm) {
                stage_ = Stage::Stopped;
            } else if (nowMs - triggeredAtMs_ >= params_.slowdownMs) {
                stage_        = Stage::Creeping;
                creepingAtMs_ = nowMs;
            }
            break;

        case Stage::Creeping:
            if (hasEcho && distanceMm <= params_.stopDistanceMm) {
                stage_ = Stage::Stopped;
            } else if (nowMs - creepingAtMs_ >= params_.creepTimeoutMs) {
                // Twardy limit: zatrzymaj się nawet, gdy przeszkoda jest poza zasięgiem lub nie ma czujnika.
                stage_ = Stage::Stopped;
            }
            break;
    }
    return stage_;
}

} // namespace kitty
