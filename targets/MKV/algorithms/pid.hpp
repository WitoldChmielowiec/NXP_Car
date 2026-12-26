/**
 * @file pid.hpp
 * @brief Deklaracja regulatora PID ogólnego przeznaczenia (silniki oraz kontrola dystansu).
 *
 * W prostych słowach:
 * Ten plik opisuje „mózg” odpowiedzialny za płynne utrzymywanie zadanej wartości —
 * na przykład obrotów koła albo odległości samochodu od przeszkody. Regulator porównuje
 * to, czego chcemy (wartość zadana), z tym, co mamy naprawdę (pomiar z czujnika),
 * i oblicza, jak mocno trzeba dodać lub odjąć gazu, żeby różnica zniknęła.
 */

#include <stdbool.h>
#include <stdint.h>

#pragma once

/**
 * @class PID
 * @brief Dyskretny regulator proporcjonalno-całkująco-różniczkujący z ograniczeniem wyjścia
 *        i zabezpieczeniem anty-windup dla członu całkującego.
 *
 * W prostych słowach:
 * Klasa łączy trzy proste sposoby reagowania na błąd:
 * - P (proporcjonalny): im większy błąd teraz, tym mocniej reagujemy.
 * - I (całkujący): jeśli mały błąd utrzymuje się długo, stopniowo zwiększamy korektę.
 * - D (różniczkujący): hamuje zbyt gwałtowne zmiany, żeby układ nie „przestrzeliwał” celu.
 */
class PID {
  private:
    float Kp; ///< Wzmocnienie członu proporcjonalnego (reakcja na bieżący błąd).
    float Ki; ///< Wzmocnienie członu całkującego (usuwanie stałego uchybu).
    float Kd; ///< Wzmocnienie członu różniczkującego (tłumienie oscylacji).

    float integral           = 0; ///< Akumulator członu całkującego (z ograniczeniem do ±maxValue).
    float previousError      = 0; ///< Błąd z poprzedniego wywołania (używany w całkowaniu metodą trapezów).
    float previousTarget     = 0; ///< Poprzednia wartość pomiaru `current` (wbrew nazwie używana do D po pomiarze).
    float previousDerivative = 0; ///< Nieużywane pole historyczne (zostawione z wcześniejszej wersji filtra D).

    float maxValue; ///< Symetryczne ograniczenie wartości wyjściowej i całki (zakres [-maxValue, +maxValue]).

  public:
    /**
     * @brief Konstruktor regulatora PID.
     * @param kp Wzmocnienie członu proporcjonalnego (P).
     * @param ki Wzmocnienie członu całkującego (I).
     * @param kd Wzmocnienie członu różniczkującego (D).
     * @param maxValue Maksymalna wartość bezwzględna wyjścia i całki.
     *
     * W prostych słowach:
     * Tworzy nowy regulator i ustawia jego „charakter” — jak ostro ma reagować (kp),
     * jak szybko usuwać drobne niedokładności (ki), jak mocno tłumić szarpanie (kd)
     * oraz jakiej maksymalnej siły sterującej nie wolno mu przekroczyć (maxValue).
     */
    PID(float kp = -1.8f, float ki = -0.0001f, float kd = 0.0f, float maxValue = 1.0f);

    /**
     * @brief Oblicza pojedynczy krok sterowania PID.
     * @param setpoint Wartość zadana (np. docelowa prędkość znormalizowana lub dystans w mm).
     * @param current Aktualna wartość zmierzona (np. z enkodera lub czujnika HC-SR04).
     * @return Sygnał sterujący ograniczony do przedziału [-maxValue, +maxValue].
     *
     * W prostych słowach:
     * Wywołuje się ją w każdej iteracji pętli sterowania. Podajemy cel i obecny pomiar,
     * a funkcja oddaje gotową „moc sterowania”, np. od -1 (maks. wstecz) do +1 (maks. przód).
     */
    float calculate(float setpoint, float current);

    /** @brief Ustawia nowe wzmocnienie Kp (człon proporcjonalny). W prostych słowach: zmienia „siłę” natychmiastowej reakcji na błąd. */
    void  setKp(float kp);
    /** @brief Zwraca aktualne wzmocnienie Kp. W prostych słowach: pozwala podejrzeć ustawienie reakcji proporcjonalnej. */
    float getKp() const;

    /** @brief Ustawia nowe wzmocnienie Ki (człon całkujący). W prostych słowach: reguluje, jak szybko układ „dokręca” korektę przy stałym niedoborze. */
    void  setKi(float ki);
    /** @brief Zwraca aktualne wzmocnienie Ki. W prostych słowach: pozwala podejrzeć ustawienie członu całkującego. */
    float getKi() const;

    /** @brief Ustawia nowe wzmocnienie Kd (człon różniczkujący). W prostych słowach: reguluje siłę tłumienia nagłych zmian i wahań. */
    void  setKd(float kd);
    /** @brief Zwraca aktualne wzmocnienie Kd. W prostych słowach: pozwala podejrzeć ustawienie tłumienia. */
    float getKd() const;
    
    /**
     * @brief Zeruje stan wewnętrzny regulatora (całkę oraz poprzedni błąd).
     *
     * W prostych słowach:
     * „Czyści pamięć” regulatora, np. tuż przed startem wyścigu albo po osiągnięciu
     * celu, żeby stare błędy z przeszłości nie psuły nowego ruchu.
     */
    void  reset() {
        integral      = 0;
        previousError = 0;
    }
};