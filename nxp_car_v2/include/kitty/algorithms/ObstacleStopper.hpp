/**
 * @file ObstacleStopper.hpp
 * @brief Deklaracja klasy `ObstacleStopper` — dwuetapowa sekwencja zatrzymania po wzorcu i przed przeszkodą.
 *
 * W prostych słowach:
 * Ten plik opisuje „asystenta hamowania”. Po zobaczeniu wzorca na torze najpierw
 * daje czas na wolniejsze przejechanie (etap zwalniania), a potem pozwala auto wolno
 * dotoczyć się do przeszkody, aż czujnik odległości zgłosi miejsce do końcowego stopu
 * (lub upłynie limit czasu dotaczania).
 */

#pragma once

#include "kitty/Params.hpp"

#include <cstdint>

namespace kitty {

/**
 * @class ObstacleStopper
 * @brief Dwuetapowa sekwencja zatrzymania: zwolnienie w czasie, potem dojazd do przeszkody.
 *
 * W prostych słowach:
 * Uruchamiana zdarzeniem wykrycia wzorca z kamer. Najpierw przez `slowdownMs` trwa
 * etap zwalniania, potem auto pełznie w stronę przeszkody, aż czujnik odległości
 * zgłosi `stopDistanceMm` albo minie czas `creepTimeoutMs`. Działa też bez czujnika:
 * przy braku echa zatrzymuje się po upływie limitu czasu dotaczania.
 */
class ObstacleStopper {
public:
    /**
     * @enum Stage
     * @brief Kolejne etapy sekwencji zatrzymania.
     *
     * W prostych słowach:
     * Mówi, na jakim etapie jesteśmy: normalna jazda, zwalnianie, powolny dojazd do przeszkody lub pełny stop.
     */
    enum class Stage : uint8_t {
        Inactive = 0, ///< Normalna jazda; żadna sekwencja zatrzymania nie trwa.
        Slowing  = 1, ///< Wzorzec widziany — zwalnianie przez `params.slowdownMs`.
        Creeping = 2, ///< Powolny dojazd do przeszkody aż do `stopDistanceMm`.
        Stopped  = 3, ///< Osiągnięto końcowy stop; auto stoi w miejscu.
    };

    /**
     * @brief Konstruktor mechanizmu zatrzymania.
     * @param params Referencja do wspólnej konfiguracji parametrów.
     *
     * W prostych słowach:
     * Podłącza wspólne ustawienia; urządzenie startuje w stanie `Inactive`.
     */
    explicit ObstacleStopper(const Params& params);

    /**
     * @brief Zeruje stan maszyny do stanu `Inactive` i czyści znaczniki czasu.
     *
     * W prostych słowach:
     * Przygotowuje hamowanie do nowego przejazdu, zapominając o poprzednim zatrzymaniu.
     */
    void   reset();
    /**
     * @brief Uruchamia sekwencję zatrzymania, jeśli jesteśmy w stanie `Inactive`.
     * @param nowMs Aktualny czas systemowy [ms] — moment rozpoczęcia zwalniania.
     *
     * W prostych słowach:
     * Zapisuje chwilę zobaczenia wzorca i przechodzi do etapu `Slowing`;
     * kolejne wywołania w trakcie zatrzymania są ignorowane.
     */
    void   trigger(uint32_t nowMs);
    /**
     * @brief Posuwa maszynę stanów o krok i zwraca aktualny etap.
     * @param distanceMm Aktualna odległość do przeszkody [mm] (`IUltrasonic::kNoEcho`, gdy brak echa).
     * @param nowMs Aktualny czas systemowy [ms].
     * @return Aktualny etap po aktualizacji.
     *
     * W prostych słowach:
     * Wywoływane w każdym cyklu sterowania. Pilnuje, kiedy etap zwalniania ma się
     * skończyć, kiedy zbliżenie do przeszkody kończy się stopem i kiedy mija limit czasu dotaczania.
     */
    Stage  update(uint16_t distanceMm, uint32_t nowMs);

    /** @brief Zwraca aktualny etap sekwencji zatrzymania. */
    Stage  stage() const { return stage_; }
    /** @brief Zwraca `true`, gdy trwa zwalnianie lub powolny dojazd do przeszkody. */
    bool   isActive() const { return stage_ == Stage::Slowing || stage_ == Stage::Creeping; }
    /** @brief Zwraca `true`, gdy auto osiągnęło końcowy stop. */
    bool   isStopped() const { return stage_ == Stage::Stopped; }

private:
    const Params& params_;              ///< Referencja do wspólnej konfiguracji parametrów.
    Stage         stage_ = Stage::Inactive; ///< Bieżący etap sekwencji zatrzymania.
    uint32_t      triggeredAtMs_ = 0;   ///< Czas uruchomienia sekwencji [ms].
    uint32_t      creepingAtMs_  = 0;   ///< Czas rozpoczęcia etapu powolnego dojazdu [ms].
};

} // namespace kitty
