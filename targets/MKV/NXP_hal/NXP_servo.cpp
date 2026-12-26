/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of servo driver
 *
 */

/**
 * @file NXP_servo.cpp
 * @brief Implementacja metod klasy `NXP_Servo` przeliczającej kąt skrętu na impulsy PWM.
 *
 * W prostych słowach:
 * Ten plik zawiera krótką matematykę zamieniającą polecenie „skręć” na dokładny czas
 * trwania impulsu (od 1 ms do 2 ms, ze środkiem 1,5 ms) rozumiany przez serwo.
 */

 #include "NXP_servo.hpp"

 /**
  * @brief Inicjalizuje PWM oraz wyznacza parametry czasowe serwa w taktach timera.
  *
  * Standardowy sygnał serwa modelarskiego przyjmuje impuls o długości 1,5 ms dla pozycji
  * centralnej oraz maksymalne odchylenie ±0,5 ms (zakres 1,0–2,0 ms) dla pełnego wychylenia ±90°.
  * Zmienna `centerTicks` przechowuje właśnie liczbę taktów odpowiadającą 1,5 ms.
  *
  * W prostych słowach:
  * Sprawdza, ile „tyknięć” timera mieści się w jednej milisekundzie, ustawia środek
  * na 1,5 ms (koła na wprost) i oblicza, o ile maksymalnie taktów możemy skrócić lub
  * wydłużyć impuls, żeby nie przekroczyć zadanego kąta `maxDegreeDeviation`.
  */
 void NXP_Servo::init(){
     pwm.init();
 
     uint32_t ticks = pwm.getTicksPerSecond() / 1000; // ticks per milliseconds (1,0 ms)
     uint32_t ticksDeviation = ticks / 2;             // 0,5 ms w taktach timera
     centerTicks = ticks + ticksDeviation;            // 1,5 ms = pozycja neutralna (prosto)
     pwm.setRawPeriod(centerTicks, pwm.getChannel());
 
     // Skalowanie maksymalnego odchylenia z pełnych 90 stopni do skonfigurowanego limitu.
     maxTicksDeviation = maxDegreeDeviation * ticksDeviation / 90;
 }
 
 /**
  * @brief Ustawia kąt wychylenia serwa na podstawie znormalizowanej wartości.
  *
  * @param value Zadane wychylenie (do którego dodawany jest `offset`).
  *
  * @note Wynikowa wartość `value + offset` jest przycinana do przedziału `[-0.9f, 0.9f]`,
  *       co pozostawia 10% marginesu bezpieczeństwa przed skrajnymi położeniami mechanicznymi
  *       (chroni serwo przed zablokowaniem i przegrzaniem na ograniczniku).
  *
  * W prostych słowach:
  * Dodaje korektę środka, pilnuje, by nie przekroczyć bezpiecznego zakresu `[-0.9, 0.9]`,
  * a następnie przesuwa długość impulsu w lewo lub w prawo względem środka `centerTicks`.
  */
 void NXP_Servo::set(float value){
     // Margines bezpieczeństwa [-0.9, 0.9] chroni mechanizm skrętu i serwo przed przeciążeniem.
     value = std::clamp(value + offset, -0.9f, 0.9f);
     currentValue = value;
     value = (float)maxTicksDeviation * value * servoMultiplier;
     pwm.setRawPeriod(centerTicks + value, pwm.getChannel());
 }
 
 /**
  * @brief Aktualizuje wartość korekty pozycji neutralnej (`offset`).
  *
  * @param value Nowa wartość przesunięcia (nie ma natychmiastowego efektu aż do kolejnego `set()`).
  *
  * W prostych słowach:
  * Zapamiętuje nową poprawkę dla jazdy na wprost, która zadziała przy kolejnym ustawieniu serwa.
  */
 void NXP_Servo::setOffset(float value) {
     offset = value;
 }
 