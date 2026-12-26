/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of motor driver
 *
 */

/**
 * @file NXP_motor.cpp
 * @brief Implementacja metod klasy `NXP_Motor` obsługującej silniki napędowe DC.
 *
 * Zawiera logikę inicjalizacji pinu Enable i kanałów PWM, przeliczania wartości
 * sterującej na wypełnienie PWM (z uwzględnieniem odwróconej polaryzacji) oraz
 * odczytu aktualnego wypełnienia.
 *
 * W prostych słowach:
 * To tutaj znajduje się faktyczny kod, który zamienia liczbę (np. `-0.4`) z algorytmu
 * jazdy na sygnały elektryczne PWM wysyłane do silników autka.
 */


#include "NXP_motor.hpp"
#include "NXP_Kitty.hpp"

/**
 * @brief Inicjalizuje pin sprzętowego załączania oraz oba kanały PWM silnika.
 *
 * Na początku wywołuje `block()`, aby mostek H pozostał wyłączony w trakcie
 * konfiguracji timerów PWM.
 *
 * W prostych słowach:
 * Przygotowuje wyjścia dla silnika w bezpiecznej kolejności: najpierw blokuje
 * sterownik silnika, a dopiero potem uruchamia generatory PWM.
 */
void NXP_Motor::init(){
    enablePin.init();
    block(); // Bezpieczeństwo: blokujemy silnik przed uruchomieniem PWM.
    pwmForward.init();
    pwmBackward.init();
}

/**
 * @brief Ustawia moc i kierunek obrotów silnika na podstawie wartości z zakresu `[-1.0f, 1.0f]`.
 *
 * @param value Zadana wartość wysterowania. Poza zakresem `[-1.0f, 1.0f]` jest przycinana.
 *
 * @warning Odwrócona polaryzacja sterowania!
 *          - `value <= 0.0f` ustawia kierunek `FORWARDS` i wysyła wypełnienie `-value` na `pwmForward`,
 *          - `value > 0.0f` ustawia kierunek `BACKWARDS` i wysyła wypełnienie `value` na `pwmBackward`.
 *          W danej chwili zawsze aktywny jest wyłącznie jeden kanał PWM (drugi dostaje `0.0f`),
 *          co zapobiega jednoczesnemu wysterowaniu obu gałęzi mostka H.
 *
 * @note Jeśli flaga `enabled` ma wartość `false`, wejściowa wartość jest nadpisywana przez `0.0f`.
 *
 * W prostych słowach:
 * Ogranicza żądaną prędkość do bezpiecznego zakresu od -100% do +100%. Jeśli silnik jest
 * programowo wyłączony, ustawia 0. Ze względu na konstrukcję/podłączenie silników w tym
 * pojeździe, ujemna wartość kręci kołem DO PRZODU, a dodatnia DO TYŁU.
 */
void NXP_Motor::setValue(float value) {

    value = std::clamp(value, -1.0f, 1.0f);

    // Programowa blokada napędu (nie rusza fizycznego pinu Enable).
    if(!enabled) value = 0.0f;

    // UWAGA: odwrócona polaryzacja!
    // Wartości niedodatnie (<= 0.0f) oznaczają jazdę DO PRZODU (FORWARDS),
    // dlatego zanegowane (-value) trafia na kanał pwmForward.
    if (value <= 0.0f) {
        motorDirection = MotorDirection::FORWARDS;
        pwmForward.setDutyCycle(-value);
        pwmBackward.setDutyCycle(0.0f); // Drugi kanał zawsze wyzerowany (ochrona mostka H).
    } else {
        // Wartości dodatnie (> 0.0f) oznaczają jazdę DO TYŁU (BACKWARDS).
        motorDirection = MotorDirection::BACKWARDS;
        pwmForward.setDutyCycle(0.0f); // Drugi kanał zawsze wyzerowany (ochrona mostka H).
        pwmBackward.setDutyCycle(value);
    }
}


/**
 * @brief Zwraca bieżące wypełnienie PWM dla ostatnio wybranego kierunku obrotów.
 *
 * @return Wypełnienie PWM z zakresu `[0.0f, 1.0f]` lub `0.0` w przypadku nieznanego kierunku.
 *
 * @note Zwracana wartość jest zawsze nieujemna — nie zawiera informacji o znaku/kierunku.
 *
 * W prostych słowach:
 * Sprawdza, w którą stronę silnik ma aktualnie jechać, i zwraca procent mocy
 * ustawiony na odpowiednim kanale PWM.
 */
float NXP_Motor::getValue() {
    switch(motorDirection){
        case MotorDirection::FORWARDS:
            return pwmForward.getDutyCycle();
        case MotorDirection::BACKWARDS:
            return pwmBackward.getDutyCycle();
        default:
            break;
    }
    return 0.0;
}
