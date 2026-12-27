/**
 * @file ILineCamera.hpp
 * @brief Interfejs kamery liniowej (128 pikseli, sterowanie SI + CLK, wyjście analogowe przez ADC).
 *
 * W prostych słowach:
 * Kamera liniowa to „oko” samochodu patrzące w jednej linii na tor. Przerwanie od sprzętowego
 * timera generuje sygnały CLK/SI i wyzwala pomiar ADC dla każdego piksela. Gdy zbierze się
 * cała klatka, sterownik ustawia flagę gotowości, którą czyta pętla główna.
 */

#pragma once

#include "kitty/Types.hpp"

namespace kitty {

/**
 * @class ILineCamera
 * @brief Kamera liniowa (128 pikseli, sygnały SI + CLK + wyjście analogowe próbkowane przez ADC).
 *
 * W prostych słowach:
 * Sterownik sam, w przerwaniu timera, zbiera kolejne piksele do bufora `LineFrame`.
 * Pętla główna sprawdza `isFrameReady()`, a gdy klatka jest gotowa, kopiuje ją przez
 * `readFrame()`. Można też sięgnąć po wewnętrzny bufor bez kopiowania przez `frame()`.
 */
class ILineCamera {
public:
    virtual ~ILineCamera() = default;

    /**
     * @brief Inicjalizuje piny kamery oraz sprzętowy timer i ADC.
     */
    virtual void init() = 0;

    /**
     * @brief Uruchamia ciągłe zbieranie klatek kamery.
     */
    virtual void start() = 0;

    /**
     * @brief Zatrzymuje zbieranie klatek kamery.
     */
    virtual void stop() = 0;

    /**
     * @brief Sprawdza, czy w buforze jest nowa, kompletna klatka.
     * @return `true`, gdy nowa klatka jest gotowa do odczytu.
     */
    virtual bool isFrameReady() const = 0;

    /**
     * @brief Kopiuje najnowszą kompletną klatkę do `out` i zeruje flagę gotowości.
     * @param out Referencja na bufor, do którego zostanie skopiowana klatka.
     * @return `true`, jeśli skopiowano nową klatkę; `false`, gdy nowej klatki nie ma.
     *
     * W prostych słowach:
     * Zabiera gotowy obraz z kamery i „zwalnia miejsce” na kolejny.
     */
    virtual bool readFrame(LineFrame& out) = 0;

    /**
     * @brief Zwraca bezpośredni dostęp do wewnętrznego bufora klatki (bez kopiowania).
     * @return Stała referencja do bieżącej klatki.
     *
     * W prostych słowach:
     * Podgląd „na żywo” do bufora sterownika — szybkie, ale trzeba uważać, bo dane mogą się
     * zmieniać w trakcie odczytu.
     */
    virtual const LineFrame& frame() const = 0;
};

} // namespace kitty
