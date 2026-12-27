/**
 * @file Menu.hpp
 * @brief Deklaracja klasy `Menu` — menu konfiguracyjne na wyświetlaczu OLED sterowane czterema przyciskami.
 *
 * W prostych słowach:
 * To jest „panel ustawień” wyświetlany na małym ekranie OLED. Za pomocą czterech przycisków
 * możesz przewijać kolejne parametry, zwiększać lub zmniejszać ich wartość, a przyciskiem RUN
 * rozpocząć przejazd — bez podłączania komputera i wgrywania programu od nowa.
 */

#pragma once

#include "kitty/Params.hpp"
#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/IGpio.hpp"

#include <cstdint>

namespace kitty {

/**
 * @class Menu
 * @brief Obsługuje wyświetlanie i edycję parametrów z `Params` na ekranie OLED.
 *
 * W prostych słowach:
 * Cztery przyciski mają stałe role: PAGE przechodzi do następnej pozycji, PLUS zwiększa
 * wartość, MINUS ją zmniejsza, a RUN zgłasza chęć startu i wyłącza menu. Dopóki menu jest
 * włączone, pokazuje ono aktualną pozycję i wartość, reagując na naciśnięcia z debouncingiem.
 */
class Menu {
public:
    /**
     * @brief Konstruktor menu.
     * @param display Wyświetlacz OLED.
     * @param btnPage Przycisk przewijania pozycji (PAGE).
     * @param btnPlus Przycisk zwiększania wartości (+).
     * @param btnMinus Przycisk zmniejszania wartości (-).
     * @param btnRun Przycisk uruchomienia przejazdu (RUN).
     * @param params Referencja do edytowanych parametrów.
     *
     * W prostych słowach:
     * Podpina menu do ekranu, czterech przycisków i wspólnego zestawu parametrów.
     */
    Menu(IDisplay& display, IGpio& btnPage, IGpio& btnPlus, IGpio& btnMinus, IGpio& btnRun, Params& params);

    /**
     * @brief Przygotowuje menu do pracy: ustawia pierwszą pozycję, zeruje stany przycisków i rysuje ekran.
     */
    void init();
    /**
     * @brief Sprawdza przyciski i przerysowuje ekran, gdy coś się zmieniło. Wywoływać co obieg pętli głównej.
     * @param nowMs Aktualny czas systemowy [ms] (używany do debouncingu przycisków).
     */
    void proc(uint32_t nowMs);

    /**
     * @brief Zwraca `true` jednokrotnie po wciśnięciu RUN i czyści zapamiętaną prośbę.
     * @return `true`, jeśli od ostatniego wywołania wciśnięto RUN.
     */
    bool consumeRunRequest();
    /**
     * @brief Wyłącza menu i czyści wyświetlacz.
     */
    void disable();
    /**
     * @brief Włącza menu i od razu je rysuje.
     */
    void enable();
    /** @brief Zwraca `true`, jeśli menu jest aktualnie włączone. */
    bool isEnabled() const { return enabled_; }

private:
    /**
     * @enum ItemType
     * @brief Typ wartości edytowanej pozycji menu.
     *
     * W prostych słowach:
     * Mówi, czy dany parametr jest liczbą zmiennoprzecinkową, całkowitą czy przełącznikiem ON/OFF.
     */
    enum class ItemType : uint8_t {
        Float, ///< Wartość zmiennoprzecinkowa (`float`).
        Int,   ///< Wartość całkowita (`uint32_t`, `uint16_t` lub `uint8_t`).
        Bool,  ///< Wartość logiczna ON/OFF (`bool`).
    };

    /**
     * @struct Item
     * @brief Opis jednej pozycji menu: etykieta, typ, wskaźnik do pola w `Params` oraz zakresy i krok.
     *
     * W prostych słowach:
     * Każdy wiersz menu to mała instrukcja: „pokaż tę nazwę, edytuj to pole parametrów,
     * zmieniaj o tyle i nie pozwól wyjść poza taki zakres”.
     */
    struct Item {
        const char* label;        ///< Etykieta wyświetlana na ekranie OLED.
        ItemType    type;         ///< Typ wartości (Float/Int/Bool).
        float    Params::* floatMember; ///< Wskaźnik do pola `float` w `Params` (lub `nullptr`).
        uint32_t Params::* uintMember;  ///< Wskaźnik do pola `uint32_t` w `Params` (lub `nullptr`).
        uint16_t Params::* u16Member;   ///< Wskaźnik do pola `uint16_t` w `Params` (lub `nullptr`).
        uint8_t  Params::* u8Member;    ///< Wskaźnik do pola `uint8_t` w `Params` (lub `nullptr`).
        bool     Params::* boolMember;  ///< Wskaźnik do pola `bool` w `Params` (lub `nullptr`).
        float step;               ///< Krok zmiany wartości przy naciśnięciu +/- .
        float min;                ///< Minimalna dozwolona wartość.
        float max;                ///< Maksymalna dozwolona wartość.
    };

    /**
     * @struct ButtonState
     * @brief Pamięta poprzedni stan jednego przycisku do wykrywania zbocza i debouncingu.
     */
    struct ButtonState {
        bool     lastPressed = false; ///< Czy przycisk był wciśnięty przy poprzednim sprawdzeniu.
        uint32_t lastPressMs = 0;     ///< Czas ostatniego zaakceptowanego naciśnięcia [ms].
    };

    /**
     * @brief Zwraca tablicę wszystkich pozycji menu.
     * @return Wskaźnik do statycznej tablicy pozycji.
     */
    static const Item* items();
    /**
     * @brief Zwraca liczbę pozycji menu.
     * @return Liczba dostępnych pozycji menu.
     */
    static uint8_t     itemCount();

    /**
     * @brief Odczytuje aktualną wartość pozycji menu z `params_`.
     * @param item Opis pozycji menu.
     * @return Wartość pozycji sprowadzona do `float`.
     */
    float getValue(const Item& item) const;
    /**
     * @brief Zapisuje wartość pozycji menu do `params_`, ograniczając ją do zakresu `min..max`.
     * @param item Opis pozycji menu.
     * @param value Nowa wartość (zostanie przycięta do dozwolonego zakresu).
     */
    void  setValue(const Item& item, float value);
    /**
     * @brief Zmienia wartość pozycji o jeden krok (dla Bool przełącza ON/OFF).
     * @param item Opis pozycji menu.
     * @param delta Kierunek zmiany: `+1` zwiększa, `-1` zmniejsza.
     */
    void  adjust(const Item& item, float delta);
    /**
     * @brief Rysuje aktualną pozycję menu na wyświetlaczu OLED.
     */
    void  render();
    /**
     * @brief Wykrywa pojedyncze naciśnięcie przycisku (zbocze opadające z debouncingiem).
     * @param button Obsługiwany przycisk (aktywny stanem niskim).
     * @param state Stan przycisku pamiętany między wywołaniami.
     * @param nowMs Aktualny czas systemowy [ms].
     * @return `true`, jeśli właśnie wykryto nowe, zaakceptowane naciśnięcie.
     */
    bool  pressedEdge(IGpio& button, ButtonState& state, uint32_t nowMs);

    IDisplay& display_; ///< Wyświetlacz OLED, na którym rysowane jest menu.
    IGpio&    btnPage_; ///< Przycisk przełączania pozycji (PAGE).
    IGpio&    btnPlus_; ///< Przycisk zwiększania wartości (+).
    IGpio&    btnMinus_; ///< Przycisk zmniejszania wartości (-).
    IGpio&    btnRun_;  ///< Przycisk uruchomienia przejazdu (RUN).
    Params&   params_;  ///< Wspólne parametry edytowane przez menu.

    uint8_t     currentItem_  = 0;      ///< Indeks aktualnie wyświetlanej pozycji menu.
    bool        enabled_      = false;  ///< Czy menu jest włączone i obsługuje przyciski.
    bool        runRequested_ = false;  ///< Czy wciśnięto RUN od ostatniego sprawdzenia.
    ButtonState pageState_{};           ///< Stan przycisku PAGE.
    ButtonState plusState_{};           ///< Stan przycisku PLUS.
    ButtonState minusState_{};          ///< Stan przycisku MINUS.
    ButtonState runState_{};            ///< Stan przycisku RUN.
};

} // namespace kitty
