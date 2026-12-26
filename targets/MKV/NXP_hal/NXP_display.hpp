/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_display.hpp
 * @brief Implementacja sterownika 4-cyfrowego wyświetlacza 7-segmentowego dla MKV58F24.
 *
 * W prostych słowach:
 * Ten plik opisuje obsługę małego, 4-cyfrowego ekranika LED zamontowanego na płytce
 * samochodu (na nim pojawia się np. „HEJA” po starcie i liczby w menu). Wyświetlacz
 * działa w logice „aktywny stan niski” — czyli wpisanie zera na pin zapala segment
 * lub wybiera konkretną cyfrę.
 */

#pragma once

#include <HALina_display.hpp>
#include "HALina.hpp"
#include "halina_config.hpp"

/**
 * @class NXP_Display
 * @brief Multipleksowany sterownik wyświetlacza 7-segmentowego podłączonego do `PORTC` / `GPIOC`.
 *
 * W prostych słowach:
 * Ponieważ wszystkie cztery cyfry dzielą te same 8 kabelków od segmentów (A–G i kropka DP),
 * mikrokontroler bardzo szybko przełącza się między kolejnymi cyframi (multipleksowanie).
 * Ludzkie oko nie widzi migotania, więc wygląda to tak, jakby wszystkie 4 cyfry świeciły naraz.
 */
class NXP_Display : public HALina_Display{
private:
    bool displayEnable = false; ///< Czy wyświetlacz jest aktualnie włączony (gaszony na czas jazdy).
public:
    /**
     * @brief Programowe odświeżanie wyświetlacza z opóźnieniem zależnym od `SYSTICK_RATE_HZ` i `REFRESH_RATE_HZ`.
     *
     * W prostych słowach:
     * Wywoływana ciągle w pętli menu — pilnuje tempa przełączania się między kolejnymi
     * cyframi, żeby napis był równy i czytelny.
     */
    void update() override;

    /**
     * @brief Przełącza wyświetlacz na następną cyfrę z uwzględnieniem preskalera.
     * @param prescaler Ile wywołań musi minąć przed przejściem na kolejną cyfrę.
     *
     * W prostych słowach:
     * Gasi na chwilę cały ekran, ustawia nowe kreski dla następnej pozycji (np. 2. cyfry)
     * i włącza jej zasilanie.
     */
    void updateISR(uint32_t prescaler);

    /**
     * @brief Konfiguruje wszystkie 12 pinów `PORTC` jako wyjścia GPIO z podwyższoną wydajnością prądową (`DSE`).
     *
     * W prostych słowach:
     * Przygotowuje nóżki procesora do sterowania diodami wyświetlacza i na start wszystko gasi.
     */
    void init() override;

    /** @brief Włącza wyświetlanie zawartości bufora. W prostych słowach: „odpala” ekranik. */
    void enable(){displayEnable = true;}

    /** @brief Wyłącza wyświetlacz i natychmiast gasi wszystkie segmenty. W prostych słowach: gasi ekranik (np. po starcie biegu). */
    void disable(){displayEnable = false; segmentsOff();}

    /**
     * @brief Konstruktor włączający sygnał zegarowy dla `PORTC`.
     *
     * W prostych słowach:
     * W ARM port nie działa, dopóki nie włączy się jego zegara — robimy to od razu tutaj.
     */
    NXP_Display() {
        SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
    }

    /**
     * @enum SEGMENT
     * @brief Maski bitowe odpowiadające pojedynczym segmentom (A–G) oraz kropce dziesiętnej (DP).
     */
    enum class SEGMENT : uint32_t {
        A = DISPLAY_A,   ///< Górny segment poziomy.
        B = DISPLAY_B,   ///< Prawy górny segment pionowy.
        C = DISPLAY_C,   ///< Prawy dolny segment pionowy.
        D = DISPLAY_D,   ///< Dolny segment poziomy.
        E = DISPLAY_E,   ///< Lewy dolny segment pionowy.
        F = DISPLAY_F,   ///< Lewy górny segment pionowy.
        G = DISPLAY_G,   ///< Środkowy segment poziomy.
        DP = DISPLAY_DP  ///< Kropka dziesiętna.
    };

    /**
     * @enum DIGIT
     * @brief Maski bitowe wybierające jedną z 4 cyfr wyświetlacza (`A1` = lewa, `A4` = prawa).
     */
    enum class DIGIT : uint32_t {
        A1 = DISPLAY_A1,
        A2 = DISPLAY_A2,
        A3 = DISPLAY_A3,
        A4 = DISPLAY_A4
    };


    /** @brief Włącza wskazaną cyfrę (rejestr `PCOR` ustawia stan niski = aktywny). */
    static void digitOn(DIGIT digit) {
        DISPLAY_GPIO->PCOR = static_cast<uint32_t>(digit);
    }

    /** @brief Wyłącza wskazaną cyfrę (rejestr `PSOR` ustawia stan wysoki = nieaktywny). */
    static void digitOff(DIGIT digit) {
        DISPLAY_GPIO->PSOR = static_cast<uint32_t>(digit);
    }

    /** @brief Przełącza stan wskazanej cyfry na przeciwny (rejestr `PTOR`). */
    static void digitToggle(DIGIT digit) {
        DISPLAY_GPIO->PTOR = static_cast<uint32_t>(digit);
    }

    /** @brief Zapala wskazany segment (stan niski na pinie przez `PCOR`). */
    static void segmentOn(SEGMENT segment) {
        DISPLAY_GPIO->PCOR = static_cast<uint32_t >(segment);
    }

    /** @brief Gasi wskazany segment (stan wysoki na pinie przez `PSOR`). */
    static void segmentOff(SEGMENT segment) {
        DISPLAY_GPIO->PSOR = static_cast<uint32_t >(segment);
    }

    /** @brief Przełącza stan wskazanego segmentu (rejestr `PTOR`). */
    static void segmentToggle(SEGMENT segment) {
        DISPLAY_GPIO->PTOR = static_cast<uint32_t >(segment);
    }

    /** @brief Gasi wszystkie 4 cyfry jednocześnie (ustawia ich piny w stan wysoki). */
    static void digitsOff() {
        constexpr uint32_t off = static_cast<uint32_t >(DIGIT::A1)
                                 | static_cast<uint32_t >(DIGIT::A2)
                                 | static_cast<uint32_t >(DIGIT::A3)
                                 | static_cast<uint32_t >(DIGIT::A4);
        DISPLAY_GPIO->PSOR = off;
    }

    /** @brief Gasi wszystkie 8 segmentów (A–G oraz DP) jednocześnie. */
    static void segmentsOff() {
        constexpr uint32_t off = static_cast<uint32_t >(SEGMENT::A)
                                 | static_cast<uint32_t >(SEGMENT::B)
                                 | static_cast<uint32_t >(SEGMENT::C)
                                 | static_cast<uint32_t >(SEGMENT::D)
                                 | static_cast<uint32_t >(SEGMENT::E)
                                 | static_cast<uint32_t >(SEGMENT::F)
                                 | static_cast<uint32_t >(SEGMENT::G)
                                 | static_cast<uint32_t >(SEGMENT::DP);
        DISPLAY_GPIO->PSOR = off;
    };
};