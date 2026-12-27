/**
 * @file Pid.hpp
 * @brief Deklaracja klasy `Pid` — dyskretny regulator PID z ograniczeniem wyjścia i anty-windup.
 *
 * W prostych słowach:
 * Ten plik opisuje uniwersalny „regulator płynności”. Porównuje wartość zadaną
 * z bieżącym pomiarem i oblicza korektę, która usuwa różnicę, nie pozwalając
 * wyjściu ani całce wymknąć się poza ustalony zakres.
 */

#pragma once

namespace kitty {

/**
 * @class Pid
 * @brief Dyskretny regulator PID z saturacją wyjścia i zabezpieczeniem anty-windup.
 *
 * W prostych słowach:
 * Przeniesiony ze starego samochodu i uporządkowany:
 * - człon różniczkujący działa na pomiarze (bez szarpnięcia przy zmianie wartości zadanej),
 * - całka jest ograniczana do limitu wyjścia,
 * - `calculate(setpoint, current)` działa iteracyjnie (bez jawnego kroku czasu `dt`).
 */
class Pid {
public:
    /**
     * @brief Konstruktor regulatora PID.
     * @param kp Wzmocnienie członu proporcjonalnego (P).
     * @param ki Wzmocnienie członu całkującego (I).
     * @param kd Wzmocnienie członu różniczkującego (D).
     * @param outputLimit Symetryczny limit wartości wyjściowej i całki [-outputLimit, +outputLimit].
     *
     * W prostych słowach:
     * Ustawia „charakter” regulatora: jak mocno reaguje na bieżący błąd, jak szybko
     * koryguje stały niedobór, jak tłumi nagłe zmiany i jakiej siły wyjścia nie może przekroczyć.
     */
    Pid(float kp = 0.0f, float ki = 0.0f, float kd = 0.0f, float outputLimit = 1.0f);

    /**
     * @brief Wykonuje pojedynczy krok sterowania PID.
     * @param setpoint Wartość zadana (cel regulacji).
     * @param current Aktualna wartość zmierzona.
     * @return Sygnał sterujący ograniczony do przedziału [-outputLimit, +outputLimit].
     *
     * W prostych słowach:
     * Liczy błąd między celem a pomiarem, dokłada go do całki (z ograniczeniem),
     * dodaje tłumienie zmian pomiaru i zwraca gotową korektę przyciętą do dozwolonego zakresu.
     */
    float calculate(float setpoint, float current);
    /**
     * @brief Zeruje stan wewnętrzny regulatora (całkę i poprzedni pomiar).
     *
     * W prostych słowach:
     * „Czyści pamięć” regulatora, żeby stare błędy nie psuły nowego ruchu
     * — np. przed startem albo po osiągnięciu celu.
     */
    void  reset();

    /** @brief Ustawia wzmocnienie członu proporcjonalnego (P). */
    void  setKp(float kp) { kp_ = kp; }
    /** @brief Ustawia wzmocnienie członu całkującego (I). */
    void  setKi(float ki) { ki_ = ki; }
    /** @brief Ustawia wzmocnienie członu różniczkującego (D). */
    void  setKd(float kd) { kd_ = kd; }
    /** @brief Ustawia symetryczny limit wyjścia i całki regulatora. */
    void  setOutputLimit(float limit) { outputLimit_ = limit; }

    /** @brief Zwraca bieżące wzmocnienie członu proporcjonalnego (P). */
    float kp() const { return kp_; }
    /** @brief Zwraca bieżące wzmocnienie członu całkującego (I). */
    float ki() const { return ki_; }
    /** @brief Zwraca bieżące wzmocnienie członu różniczkującego (D). */
    float kd() const { return kd_; }
    /** @brief Zwraca bieżący limit wyjścia i całki regulatora. */
    float outputLimit() const { return outputLimit_; }

private:
    float kp_;                   ///< Wzmocnienie członu proporcjonalnego (P).
    float ki_;                   ///< Wzmocnienie członu całkującego (I).
    float kd_;                   ///< Wzmocnienie członu różniczkującego (D).
    float outputLimit_;          ///< Symetryczny limit wyjścia i całki [-outputLimit, +outputLimit].
    float integral_ = 0.0f;      ///< Akumulator członu całkującego (ograniczany do ±outputLimit_).
    float previousMeasurement_ = 0.0f; ///< Poprzednia wartość pomiaru `current` (do pochodnej po pomiarze).
    bool  hasPrevious_ = false;  ///< `true`, gdy zapisano już poprzedni pomiar (pierwsza iteracja bez pochodnej).
};

} // namespace kitty
