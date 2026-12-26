/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of servo driver
 *
 */

/**
 * @file NXP_servo.hpp
 * @brief Sterownik serwomechanizmu skrętu kół dla warstwy HALina na NXP MKV.
 *
 * Wykorzystuje obiekt `NXP_PWM` do generowania standardowego sygnału sterującego
 * serwomechanizmu modelarskiego (impuls centralny 1,5 ms, odchylenie ±0,5 ms skalowane
 * zgodnie z `maxDegreeDeviation` i `servoMultiplier`).
 *
 * W prostych słowach:
 * To „kierownica” naszego autka NXP Cup. Klasa tłumaczy polecenie skrętu
 * (np. `-0.5` w lewo, `0` prosto, `+0.5` w prawo) na długość impulsu dla serwa.
 */

 #pragma once

 #include <bits/algorithmfwd.h>
 #include "HALina.hpp"
 #include "NXP_pwm.hpp"
 
 class Kitty;
 
 /**
  * @brief Implementacja sterownika serwa modelarskiego opartego na `NXP_PWM`.
  *
  * Umożliwia ustawienie pozycji neutralnej z korektą mechaniczną (`offset`), ograniczenie
  * maksymalnego kąta wychylenia oraz awaryjne wyłączenie sygnału PWM.
  *
  * W prostych słowach:
  * Zarządza serwem skręcającym przednie koła. Dba o to, by koła nie wychylały się
  * za daleko i nie zablokowały mechanizmu skrętu.
  */
 class NXP_Servo : public halina::Servo{
 private:
     float offset;               ///< Mechaniczny trym/korekta punktu środkowego (dodawana do zadanej wartości).
     uint16_t centerTicks;       ///< Liczba taktów timera odpowiadająca impulsowi neutralnemu 1,5 ms.
     NXP_PWM& pwm;               ///< Referencja do kanału PWM generującego sygnał dla serwa.
     uint8_t maxDegreeDeviation; ///< Maksymalne dopuszczalne wychylenie kątowe (przycinane do `[0, 90]` stopni).
     uint32_t maxTicksDeviation; ///< Maksymalne wychylenie wyrażone w taktach timera względem `centerTicks`.
     float servoMultiplier;      ///< Współczynnik skalowania lub odwrócenia kierunku skrętu (np. `-1.0f`).
     float currentValue = 0.0;   ///< Ostatnio zadana i ograniczona wartość pozycji (po dodaniu `offset`).
 
 public:
     /**
      * @brief Konstruktor sterownika serwa.
      *
      * @param offset             Korekta pozycji neutralnej (w jednostkach znormalizowanego skrętu).
      * @param pwm                Referencja do kanału `NXP_PWM` sterującego serwem.
      * @param maxDegreeDeviation Maksymalny kąt odchylenia od środka (przycinany do `[0, 90]` stopni).
      * @param servoMultiplier    Mnożnik skali/polaryzacji skrętu (pozwala np. odwrócić kierunek).
      *
      * W prostych słowach:
      * Tworzy obiekt serwa, ustawia jego fizyczne ograniczenia kąta, poprawkę na krzywo
      * zamontowany orczyk oraz ewentualne odwrócenie kierunku skrętu.
      */
     NXP_Servo(float offset, NXP_PWM& pwm, uint8_t maxDegreeDeviation, float servoMultiplier) : offset(offset), pwm(pwm), servoMultiplier(servoMultiplier) {
         this->maxDegreeDeviation = std::clamp(maxDegreeDeviation, (uint8_t)0, (uint8_t)90);
     }
 
     /**
      * @brief Inicjalizuje kanał PWM, wyznacza `centerTicks` (1,5 ms) oraz `maxTicksDeviation` i centruje serwo.
      *
      * W prostych słowach:
      * Przelicza czasy impulsów na „tyknięcia” timera i od razu ustawia koła na wprost.
      */
     void init() override;
 
     /**
      * @brief Ustawia znormalizowane wychylenie serwa (z ograniczeniem do `[-0.9f, 0.9f]`).
      *
      * @param value Zadana pozycja skrętu (0 = prosto).
      *
      * W prostych słowach:
      * Skręca koła o zadaną wartość, dodając najpierw korektę mechaniczną i dbając,
      * by nie uderzyć w krańcowe ograniczniki serwa.
      */
     void set(float) override;
 
     /**
      * @brief Zmienia bieżącą korektę punktu środkowego (`offset`).
      *
      * @param offset Nowa wartość przesunięcia pozycji neutralnej.
      *
      * W prostych słowach:
      * Pozwala w locie (np. podczas kalibracji) poprawić ustawienie jazdy na wprost.
      */
     void setOffset(float offset);
 
     /**
      * @brief Zwraca ostatnio ustawioną (po dodaniu `offset` i przycięciu) wartość skrętu.
      *
      * @return Bieżąca znormalizowana pozycja z zakresu `[-0.9f, 0.9f]`.
      *
      * W prostych słowach:
      * Pozwala podejrzeć, na jaką wartość aktualnie skręcone jest serwo.
      */
     float get(){return currentValue;};
 
     /**
      * @brief Wyłącza sygnał PWM (ustawia długość impulsu na 0 taktów).
      *
      * W prostych słowach:
      * Przestaje wysyłać impulsy do serwa, dzięki czemu serwo „puszcza” i nie pobiera
      * prądu na utrzymywanie pozycji (np. podczas zatrzymania awaryjnego).
      */
     void disable() {
         pwm.setRawPeriod(0, pwm.getChannel());
     }
 };
 