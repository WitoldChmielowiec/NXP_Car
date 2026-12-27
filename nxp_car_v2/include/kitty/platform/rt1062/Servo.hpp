/**
 * @file Servo.hpp
 * @brief Nagłówek sterownika serwa kierownicy RC dla RT1062.
 *
 * W prostych słowach:
 * Serwo kieruje przednimi kołami autka. Steruje się nim sygnałem PWM, w którym długość
 * impulsu (np. od 1000 do 2000 mikrosekund) odpowiada za kąt skrętu. Ta klasa przelicza
 * wygodną pozycję -1..+1 na odpowiednie wypełnienie PWM.
 */
#pragma once

#include "kitty/hal/IPwm.hpp"
#include "kitty/hal/IServo.hpp"

namespace kitty::rt1062 {

/**
 * @class Servo
 * @brief Serwo kierownicy RC napędzane jednym kanałem PWM (zwykle 50 Hz).
 *
 * W prostych słowach:
 * Zamienia pozycję od -1.0 (maksymalnie w lewo) przez 0.0 (środek) do +1.0 (maksymalnie
 * w prawo) na czas impulsu PWM, a potem na wypełnienie sygnału. Zaślepka: samo PWM jest
 * jeszcze udawane.
 */
class Servo final : public IServo {
public:
    /**
     * @struct PulseConfig
     * @brief Konfiguracja czasów impulsów PWM sterujących serwem (w mikrosekundach).
     *
     * W prostych słowach:
     * Opisuje, ile trwa impuls na skrajnych pozycjach i jak długi jest cały okres PWM.
     */
    struct PulseConfig {
        float minPulseUs; ///< Szerokość impulsu w mikrosekundach przy pozycji -1.0.
        float maxPulseUs; ///< Szerokość impulsu w mikrosekundach przy pozycji +1.0.
        float periodUs;   ///< Okres PWM w mikrosekundach (domyślnie 50 Hz). @todo(hw) Nowe serwo może mieć 200 Hz.

        /**
         * @brief Konstruktor konfiguracji czasów impulsów.
         * @param minUs Minimalna szerokość impulsu w mikrosekundach (domyślnie 1000).
         * @param maxUs Maksymalna szerokość impulsu w mikrosekundach (domyślnie 2000).
         * @param period Okres PWM w mikrosekundach (domyślnie 20000 = 50 Hz).
         */
        constexpr PulseConfig(float minUs = 1000.0f, float maxUs = 2000.0f,
                              float period = 20000.0f)
            : minPulseUs(minUs), maxPulseUs(maxUs), periodUs(period) {}
    };

    /**
     * @brief Konstruktor przypisujący kanał PWM i konfigurację impulsów.
     * @param pwm Referencja do kanału PWM sterującego serwem.
     * @param config Czasy impulsów PWM (domyślnie 1000–2000 µs w okresie 20 ms).
     *
     * W prostych słowach:
     * Zapamiętuje, którym kanałem PWM sterować serwo i jakie czasy impulsów odpowiadają
     * skrajnym położeniom kierownicy.
     */
    Servo(IPwm& pwm, PulseConfig config = {});

    /** @brief Inicjalizuje PWM, włącza wyjście i ustawia serwo na środek. */
    void  init() override;
    /**
     * @brief Ustawia położenie serwa.
     * @param normalized Pozycja z zakresu -1.0..+1.0 (0.0 = środek, przycinana do zakresu).
     *
     * W prostych słowach:
     * Liczy odpowiednią długość impulsu i ustawia wypełnienie PWM, żeby serwo obróciło się
     * w wybrane miejsce.
     */
    void  setPosition(float normalized) override;
    /** @brief Ustawia serwo w pozycji środkowej (0.0). */
    void  center() override;
    /** @brief Wyłącza serwo: wypełnienie PWM = 0 i wyłączenie wyjścia. */
    void  disable() override;
    /** @brief Zwraca ostatnio ustawioną pozycję (-1.0..+1.0). */
    float position() const override { return position_; }

private:
    IPwm&       pwm_;              ///< Kanał PWM sterujący serwem.
    PulseConfig config_;           ///< Konfiguracja czasów impulsów i okresu PWM.
    float       position_ = 0.0f;  ///< Ostatnio ustawiona pozycja (-1.0..+1.0).
};

} // namespace kitty::rt1062
