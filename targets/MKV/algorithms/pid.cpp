/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Dominik Michalczyk
 *
 * @file pid.cpp
 * @brief Implementacja dyskretnego regulatora PID z anty-windup i pochodną po pomiarze.
 *
 * W prostych słowach:
 * Ten plik zawiera konkretną matematykę regulatora PID używanego przez nasz samochód.
 * W kodzie korzystają z niego trzy obiekty: dwa do pilnowania obrotów lewego i prawego
 * koła podczas jazdy oraz trzeci (`distancePID`) do łagodnego zatrzymania się przed
 * przeszkodą zmierzoną czujnikiem ultradźwiękowym.
 */


#include "pid.hpp"

#include <iostream>

/**
 * @brief Inicjalizuje parametry wzmocnień i limit wyjścia regulatora PID.
 * @param kp Wzmocnienie członu proporcjonalnego.
 * @param ki Wzmocnienie członu całkującego.
 * @param kd Wzmocnienie członu różniczkującego.
 * @param maxValue Maksymalna wartość bezwzględna wyjścia i całki.
 *
 * W prostych słowach:
 * Zapisuje przekazane nastawy do pól klasy, żeby były gotowe do kolejnych obliczeń.
 */
PID::PID(float kp, float ki, float kd, float maxValue) {
    Kp             = kp;
    Ki             = ki;
    Kd             = kd;
    this->maxValue = maxValue;
}

/**
 * @brief Wylicza nową wartość sygnału sterującego na podstawie wartości zadanej i pomiaru.
 * @param setpoint Wartość oczekiwana (cel).
 * @param current Wartość aktualnie zmierzona.
 * @return Sygnał sterujący przycięty do przedziału [-maxValue, +maxValue].
 *
 * W prostych słowach:
 * 1. Liczy błąd (ile brakuje do celu).
 * 2. Dodaje ten błąd do „pamięci” (całki), żeby zlikwidować stały niedobór mocy.
 * 3. Sprawdza, jak szybko zmienia się sam pomiar, aby wygładzić reakcję.
 * 4. Sumuje wszystkie trzy składniki i pilnuje, by wynik nie wyszedł poza dozwolony zakres.
 */
float PID::calculate(float setpoint, float current) {
    // Uchyb regulacji: dodatni gdy pomiar jest poniżej celu.
    float error = setpoint - current;

    // Całkowanie numeryczne metodą trapezów (średnia z bieżącego i poprzedniego błędu).
    integral += Ki * (error + previousError) / 2.0f;
    // Zabezpieczenie anty-windup: całka nie może urosnąć ponad limit wyjścia.
    float maxIntegral = maxValue;
    if (integral > maxIntegral) integral = maxIntegral;
    if (integral < -maxIntegral) integral = -maxIntegral;

    // Pochodna po pomiarze (derivative-on-measurement): unika „szarpnięcia” przy skoku setpointu.
    // Uwaga: znak '+' oznacza, że przy dodatnim Kd wzrost pomiaru podnosi wyjście (niestandardowe,
    // dlatego Kd trzeba dobierać ostrożnie i pamiętać o konwencji znaków w układzie).
    float derivative = (current - previousTarget) * Kd;

    // Zapamiętanie próbek na potrzeby następnej iteracji.
    previousError      = error;
    previousTarget     = current;

    // Suma wszystkich trzech członów regulatora i saturacja do [-maxValue, +maxValue].
    float output = Kp * error + integral + derivative;
    if (output > maxValue) output = maxValue;
    if (output < -maxValue) output = -maxValue;

    return output;
}

/** @brief Aktualizuje wzmocnienie Kp. W prostych słowach: zmienia siłę reakcji proporcjonalnej „w locie”. */
void PID::setKp(float kp) { Kp = kp; }

/** @brief Zwraca bieżące wzmocnienie Kp. W prostych słowach: odczytuje ustawioną wartość P. */
float PID::getKp() const { return Kp; }

/** @brief Aktualizuje wzmocnienie Ki. W prostych słowach: zmienia siłę członu całkującego „w locie”. */
void PID::setKi(float ki) { Ki = ki; }

/** @brief Zwraca bieżące wzmocnienie Ki. W prostych słowach: odczytuje ustawioną wartość I. */
float PID::getKi() const { return Ki; }

/** @brief Aktualizuje wzmocnienie Kd. W prostych słowach: zmienia siłę członu różniczkującego „w locie”. */
void PID::setKd(float kd) { Kd = kd; }

/** @brief Zwraca bieżące wzmocnienie Kd. W prostych słowach: odczytuje ustawioną wartość D. */
float PID::getKd() const { return Kd; }