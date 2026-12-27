/**
 * @file IMotor.hpp
 * @brief Interfejs pojedynczego silnika szczotkowego napędzanego przez mostek H (bez enkodera).
 *
 * W prostych słowach:
 * Silnik napędowy samochodu. Można mu podać „moc” od -1 (pełny wstecz) przez 0 (luz)
 * do +1 (pełny przód), zahamować go, włączyć/wyłączyć oraz odczytać bieżący stan.
 */

#pragma once

namespace kitty {

/**
 * @class IMotor
 * @brief Pojedynczy szczotkowy silnik napędowy za mostkiem H (bez enkodera).
 *
 * W prostych słowach:
 * Sterowanie odbywa się przez znakowaną moc: dodatnia jedzie do przodu, ujemna do tyłu,
 * zero oznacza swobodne toczenie (luz). Brak enkodera oznacza, że sterownik nie wie,
 * z jaką faktycznie prędkością kręci się wał.
 */
class IMotor {
public:
    virtual ~IMotor() = default;

    /**
     * @brief Inicjalizuje piny mostka H oraz kanały PWM silnika.
     */
    virtual void init() = 0;

    /**
     * @brief Ustawia znakowaną moc silnika.
     * @param power Moc w zakresie [-1.0, +1.0]; wartości dodatnie = do przodu, 0 = luz.
     *
     * W prostych słowach:
     * „Jedź z taką mocą” — np. 0.5 to połowa mocy do przodu, -0.5 to połowa do tyłu.
     */
    virtual void setPower(float power) = 0;

    /**
     * @brief Hamuje silnik (zwiera uzwojenia przez mostek H).
     */
    virtual void brake() = 0;

    /**
     * @brief Włącza lub wyłącza wyjście mostka H.
     * @param enabled `true` = mostek aktywny, `false` = wyłączony.
     */
    virtual void setEnabled(bool enabled) = 0;

    /**
     * @brief Zwraca ostatnio ustawioną moc silnika.
     * @return Moc w zakresie [-1.0, +1.0].
     */
    virtual float power() const = 0;

    /**
     * @brief Sprawdza, czy wyjście mostka H jest włączone.
     * @return `true`, jeśli silnik jest włączony; w przeciwnym razie `false`.
     */
    virtual bool enabled() const = 0;
};

} // namespace kitty
