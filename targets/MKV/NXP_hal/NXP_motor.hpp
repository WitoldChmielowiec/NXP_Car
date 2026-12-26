/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * NXP HALina implementation of motor driver
 *
 */

/**
 * @file NXP_motor.hpp
 * @brief Implementacja sterownika silników DC dla mikrokontrolera NXP MKV w warstwie HALina.
 *
 * Plik definiuje dwie klasy:
 * - `NXP_Motor` – sterowanie pojedynczym silnikiem napędowym (dwa kanały PWM dla jazdy
 *   przód/tył oraz pin sprzętowego załączania mostka H),
 * - `NXP_Motors` – wygodna klasa opakowująca obsługę pary silników (lewego i prawego).
 *
 * W prostych słowach:
 * To tutaj znajdują się „mięśnie” naszego autonomicznego autka NXP Cup.
 * Kod decyduje, czy silniki mają jechać do przodu, do tyłu czy się zatrzymać,
 * a także pozwala je bezpiecznie wyłączyć jednym poleceniem.
 */

#pragma once

#include <utility>
#include "HALina.hpp"
#include "NXP_pwm.hpp"

class Kitty;
class NXP_Motors;

/**
 * @brief Sterownik pojedynczego silnika napędowego DC z wykorzystaniem dwóch kanałów PWM.
 *
 * Klasa implementuje interfejs `halina::Motor`. Wykorzystuje dwa niezależne sygnały PWM
 * (osobny dla jazdy do przodu i osobny dla jazdy do tyłu, typowo podłączone do wejść
 * mostka H) oraz pin GPIO `enablePin` do sprzętowego załączania/blokowania stopnia mocy.
 *
 * @warning Polaryzacja metody `setValue()` jest odwrócona: wartości niedodatnie
 *          (`<= 0.0f`) odpowiadają jeździe do przodu (`FORWARDS`), a dodatnie (`> 0.0f`)
 *          jeździe do tyłu (`BACKWARDS`). Szczegóły w opisie `NXP_Motor::setValue()`.
 *
 * W prostych słowach:
 * Klasa odpowiada za obsługę jednego koła (lewego lub prawego).
 * Pozwala ustawić siłę napędu i kierunek obrotów oraz zablokować silnik sprzętowo
 * (przez pin Enable) lub programowo (wymuszając zero na sygnale PWM).
 */
class NXP_Motor : public halina::Motor{
    friend class NXP_Motors;
private:
    /**
     * @brief Kierunek obrotów silnika.
     *
     * W prostych słowach:
     * Proste wyliczenie mówiące, czy koło kręci się do przodu (`FORWARDS`),
     * czy do tyłu (`BACKWARDS`).
     */
    enum class MotorDirection{
    FORWARDS = 0,  ///< Jazda do przodu (aktywny kanał `pwmForward`).
    BACKWARDS = 1  ///< Jazda do tyłu (aktywny kanał `pwmBackward`).
};
    int32_t speed = 0;         ///< Zmienna pomocnicza prędkości (nieużywana w bieżącej implementacji).
    NXP_PWM& pwmForward;       ///< Referencja do kanału PWM dla kierunku do przodu.
    NXP_PWM& pwmBackward;      ///< Referencja do kanału PWM dla kierunku do tyłu.
    PWM_Filter filter;         ///< Filtr sygnału (zarezerwowany/nieużywany w bieżącej implementacji).
    NXP_GPIO enablePin;        ///< Pin GPIO sterujący sprzętowym wejściem Enable mostka H.
    MotorDirection motorDirection = MotorDirection::FORWARDS; ///< Ostatnio ustawiony kierunek obrotów.

    bool enabled = true;       ///< Programowy przełącznik zezwolenia na pracę silnika.

public:
    /**
     * @brief Konstruktor sterownika pojedynczego silnika.
     *
     * @param pwmForward  Referencja do obiektu PWM sterującego jazdą do przodu.
     * @param pwmBackward Referencja do obiektu PWM sterującego jazdą do tyłu.
     * @param enablePin   Referencja do pinu GPIO włączającego/blokującego sterownik silnika.
     *
     * W prostych słowach:
     * Tworzy obiekt reprezentujący jeden silnik i zapisuje, które kanały PWM
     * oraz który pin zasilania/blokady są do niego fizycznie podłączone na płytce.
     */
    NXP_Motor(NXP_PWM& pwmForward, NXP_PWM& pwmBackward, NXP_GPIO& enablePin) :
            pwmForward(pwmForward), pwmBackward(pwmBackward), enablePin(enablePin) { }

    /**
     * @brief Inicjalizuje peryferia silnika (pin Enable oraz oba kanały PWM).
     *
     * W prostych słowach:
     * Przygotowuje wyjścia mikrokontrolera do sterowania silnikiem i na start
     * blokuje mostek H, żeby autko nie ruszyło przypadkowo zaraz po włączeniu zasilania.
     */
    void init() override;

    /**
     * @brief Ustawia wartość wypełnienia i kierunek pracy silnika.
     *
     * @param value Zadane wysterowanie z zakresu `[-1.0f, 1.0f]` (poza zakresem jest przycinane).
     *
     * @warning Odwrócona polaryzacja! Wartość `<= 0.0f` oznacza jazdę DO PRZODU
     *          (`FORWARDS`, wypełnienie `-value`), a wartość `> 0.0f` oznacza jazdę DO TYŁU
     *          (`BACKWARDS`, wypełnienie `value`). Wynika to z orientacji silników lub
     *          okablowania mostka H w modelu.
     *
     * W prostych słowach:
     * Włącza silnik z określoną mocą (od 0% do 100%) w wybranym kierunku.
     * Uwaga: przez odwróconą polaryzację ujemne liczby rozpędzają autko do przodu!
     */
    void setValue(float) override;

    /**
     * @brief Zwraca bieżące wypełnienie PWM aktywnego kierunku.
     *
     * @return Wartość z zakresu `[0.0f, 1.0f]` (bez znaku wskazującego kierunek).
     *
     * @note Metoda zwraca samą wielkość wypełnienia (moduł), nie uwzględnia tego,
     *       czy silnik jedzie do przodu, czy do tyłu.
     *
     * W prostych słowach:
     * Pozwala sprawdzić, jak mocno aktualnie wysterowany jest silnik (jaki procent mocy ma zadany).
     */
    float getValue() override;

    /**
     * @brief Sprzętowo blokuje silnik (ustawia stan niski na `enablePin`).
     *
     * W prostych słowach:
     * Wyłącza sterownik silnika na poziomie elektrycznym — nawet jeśli PWM coś wysyła, koło nie zakręci się.
     */
    void block() override { enablePin.reset(); }

    /**
     * @brief Sprzętowo odblokowuje silnik (ustawia stan wysoki na `enablePin`).
     *
     * W prostych słowach:
     * Pozwala sterownikowi silnika przekazywać prąd do uzwojeń (zdejmuje sprzętową blokadę).
     */
    void run() override { enablePin.set(); };

    /**
     * @brief Ustawia programową flagę zezwolenia na jazdę.
     *
     * @param enable `true` – silnik reaguje na `setValue()`; `false` – wymuszane jest `0.0f`.
     *
     * @note Działa inaczej niż `block()`/`run()`: nie zmienia stanu pinu fizycznego `enablePin`,
     *       lecz jedynie zeruje zadaną wartość podczas wywołania `setValue()`.
     *
     * W prostych słowach:
     * To taki programowy „wyłącznik awaryjny” — gdy jest ustawiony na `false`,
     * silnik dostanie zawsze zerową moc niezależnie od tego, co każe mu algorytm jazdy.
     */
    void setEnabled(bool enable) { this->enabled = enable; }

};

/**
 * @brief Klasa agregująca parę silników napędowych (lewy i prawy).
 *
 * Umożliwia jednoczesną inicjalizację, zadawanie prędkości (z możliwością różnicowania
 * lewego i prawego koła np. na zakrętach) oraz wspólne blokowanie/odblokowywanie obu kół.
 *
 * W prostych słowach:
 * Zamiast wywoływać każdą komendę osobno dla lewego i prawego silnika, główny kod
 * autka może wydawać polecenia obu silnikom naraz przez tę klasę.
 */
class NXP_Motors {
    NXP_Motor& left;   ///< Referencja do lewego silnika napędowego.
    NXP_Motor& right;  ///< Referencja do prawego silnika napędowego.

public:
    /**
     * @brief Inicjalizuje oba silniki (lewy i prawy).
     *
     * W prostych słowach:
     * Uruchamia i przygotowuje do pracy oba tylne silniki napędowe naraz.
     */
    void init() {
        left.init();
        right.init();
    }

    /**
     * @brief Ustawia niezależne wysterowanie dla lewego i prawego silnika.
     *
     * @param leftValue  Wartość dla lewego silnika `[-1.0f, 1.0f]` (`<= 0` = przód).
     * @param rightValue Wartość dla prawego silnika `[-1.0f, 1.0f]` (`<= 0` = przód).
     *
     * W prostych słowach:
     * Pozwala jednocześnie ustawić moc obu kół — osobno lewego i prawego, co przydaje się
     * przy realizacji elektronicznego dyferencjału w zakrętach.
     */
    void setValue(float leftValue, float rightValue) {
        left.setValue(leftValue);
        right.setValue(rightValue);
    }

    /**
     * @brief Odczytuje bieżące wypełnienie PWM obu silników.
     *
     * @return Para `std::pair<float, float>` gdzie `first` = lewy, `second` = prawy silnik.
     *
     * W prostych słowach:
     * Zwraca razem informacje o aktualnym wysterowaniu lewego i prawego koła.
     */
    std::pair<float, float> getValue() {
        std::pair<float, float> ret;
        ret.first = left.getValue();
        ret.second = right.getValue();
        return ret;
    }

    /**
     * @brief Sprzętowo blokuje oba silniki jednocześnie.
     *
     * W prostych słowach:
     * Natychmiast wyłącza oba mostki H, odcinając napęd na obu kołach.
     */
    void block() {
        left.block();
        right.block();
    }

    /**
     * @brief Programowo włącza lub wyłącza oba silniki.
     *
     * @param enable `true` – oba silniki aktywne, `false` – wymuszane `0.0f`.
     *
     * W prostych słowach:
     * Przełącza programową blokadę jazdy dla lewego i prawego silnika naraz.
     */
    void setEnabled(bool enable) {
        left.setEnabled(enable);
        right.setEnabled(enable);
    }

    /**
     * @brief Sprzętowo odblokowuje oba silniki jednocześnie.
     *
     * W prostych słowach:
     * Zdejmuje sprzętową blokadę z obu mostków H, żeby autko mogło jechać.
     */
    void run() {
        left.run();
        right.run();
    }

    /**
     * @brief Konstruktor klasy opakowującej parę silników.
     *
     * @param left  Referencja do lewego silnika.
     * @param right Referencja do prawego silnika.
     *
     * W prostych słowach:
     * Łączy lewy i prawy silnik w jeden wspólny obiekt napędowy.
     */
    NXP_Motors(NXP_Motor& left, NXP_Motor& right) : left(left), right(right) { }
};