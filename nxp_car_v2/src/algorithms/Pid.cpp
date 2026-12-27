/**
 * @file Pid.cpp
 * @brief Implementacja dyskretnego regulatora PID z ograniczeniem wyjścia i anty-windup.
 *
 * W prostych słowach:
 * Ten plik zawiera matematykę regulatora PID. Liczy błąd między celem a pomiarem,
 * gromadzi całkę (bez przekraczania limitu), dodaje człon różniczkujący działający
 * na pomiarze i zwraca wygładzoną korektę ograniczoną do dozwolonego zakresu.
 */

#include "kitty/algorithms/Pid.hpp"

#include <algorithm>

namespace kitty {

/**
 * @brief Konstruktor regulatora PID.
 * @param kp Wzmocnienie członu proporcjonalnego (P).
 * @param ki Wzmocnienie członu całkującego (I).
 * @param kd Wzmocnienie członu różniczkującego (D).
 * @param outputLimit Symetryczny limit wartości wyjściowej i całki [-outputLimit, +outputLimit].
 *
 * W prostych słowach:
 * Zapisuje przekazane nastawy i limit wyjścia do pól klasy, gotowe do kolejnych obliczeń.
 */
Pid::Pid(float kp, float ki, float kd, float outputLimit)
    : kp_(kp), ki_(ki), kd_(kd), outputLimit_(outputLimit) {}

/**
 * @brief Wykonuje pojedynczy krok sterowania PID.
 * @param setpoint Wartość zadana (cel regulacji).
 * @param current Aktualna wartość zmierzona.
 * @return Sygnał sterujący ograniczony do przedziału [-outputLimit, +outputLimit].
 *
 * W prostych słowach:
 * 1. Liczy błąd między celem a pomiarem.
 * 2. Dokłada błąd do całki i przycina ją do limitu wyjścia (anty-windup).
 * 3. Liczy pochodną po pomiarze (bez szarpnięcia przy zmianie celu).
 * 4. Sumuje wszystkie trzy składniki i przycina wynik do dozwolonego zakresu.
 */
float Pid::calculate(float setpoint, float current) {
    const float error = setpoint - current;

    // Całka z zabezpieczeniem anty-windup: nigdy większa niż limit wyjścia.
    integral_ += ki_ * error;
    integral_ = std::clamp(integral_, -outputLimit_, outputLimit_);

    // Pochodna po pomiarze: brak szarpnięcia przy zmianie wartości zadanej.
    float derivative = 0.0f;
    if (hasPrevious_) {
        derivative = -kd_ * (current - previousMeasurement_);
    }
    previousMeasurement_ = current;
    hasPrevious_ = true;

    const float output = kp_ * error + integral_ + derivative;
    return std::clamp(output, -outputLimit_, outputLimit_);
}

/**
 * @brief Zeruje stan wewnętrzny regulatora (całkę i poprzedni pomiar).
 *
 * W prostych słowach:
 * „Czyści pamięć” regulatora i sprawia, że kolejny krok zaczyna się bez pochodnej
 * z poprzedniego pomiaru.
 */
void Pid::reset() {
    integral_ = 0.0f;
    previousMeasurement_ = 0.0f;
    hasPrevious_ = false;
}

} // namespace kitty
