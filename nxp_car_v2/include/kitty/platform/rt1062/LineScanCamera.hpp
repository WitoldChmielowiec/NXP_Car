/**
 * @file LineScanCamera.hpp
 * @brief Nagłówek sterownika kamery liniowej (128 pikseli, SI + CLK + ADC) dla RT1062.
 *
 * W prostych słowach:
 * To są „oczy” naszego autka. Kamera widzi jeden poziomy pasek przed samochodem,
 * a sterownik ma ją taktować zegarem CLK, wysyłać impuls startu SI i mierzyć jasność
 * kolejnych 128 pikseli. Na razie to zaślepka — prawdziwy odczyt sprzętowy dopiero powstanie.
 */
#pragma once

#include "kitty/hal/ILineCamera.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/**
 * @class LineScanCamera
 * @brief Sterownik kamery liniowej dla RT1062. Zaślepka (STUB).
 *
 * W prostych słowach:
 * Przechowuje parametry kamery (piny CLK/SI, kanał ADC) oraz ostatnio złożoną ramkę obrazu.
 * W docelowej wersji będzie odtwarzać stary automat stanów SI/CLK na timerze RT1062
 * i próbkować wyjście analogowe kamery przetwornikiem ADC (12 bitów na piksel).
 *
 * @todo(hw) Docelowo potrzebne będą:
 *  - timer (QuadTimer albo PIT/FlexPWM) generujący automat stanów CLK/SI,
 *  - 12-bitowy ADC (ADC1/ADC2) próbkujący wyjście analogowe kamery raz na piksel,
 *  - bezpieczne dla przerwań podwójne buforowanie (ISR pisze, pętla główna czyta).
 * @todo(hw) Przenieść stary automat stanów `NXP_Camera` z MKV (czasy SI/CLK z zadaną
 *       częstotliwością) na peryferia timer + ADC układu RT1062.
 */
class LineScanCamera final : public ILineCamera {
public:
    /**
     * @brief Konstruktor zapisujący piny kamery i numer kanału ADC.
     * @param clockPad Nazwa pinu zegara CLK kamery.
     * @param siPad Nazwa pinu startu integracji SI.
     * @param adcChannel Numer kanału ADC podłączonego do wyjścia analogowego kamery.
     *
     * W prostych słowach:
     * Zapamiętuje, do których nóżek podpięta jest kamera i którym kanałem przetwornika
     * będą mierzone jej napięcia.
     */
    LineScanCamera(const char* clockPad, const char* siPad, uint8_t adcChannel);

    /** @brief Inicjalizuje piny CLK/SI, kanał ADC i timer (obecnie zeruje bufor ramki). */
    void init() override;
    /** @brief Włącza ciągłe pobieranie ramek przez kamerę. */
    void start() override;
    /** @brief Zatrzymuje kamerę i czyści flagę gotowości ramki. */
    void stop() override;
    /** @brief Sprawdza, czy w buforze jest nowa, gotowa ramka. */
    bool isFrameReady() const override;
    /**
     * @brief Kopiuje najnowszą ramkę do `out` i zeruje flagę gotowości.
     * @param out Bufor, do którego zostanie skopiowany obraz 128 pikseli.
     * @return `true`, jeśli ramka była gotowa; `false`, gdy brak nowych danych.
     *
     * W prostych słowach:
     * Oddaje programowi gotowy obrazek toru i zaznacza, że został już odebrany.
     */
    bool readFrame(LineFrame& out) override;
    /** @brief Zwraca referencję do wewnętrznego bufora ramki (bez kopiowania). */
    const LineFrame& frame() const override { return frame_; }

    /**
     * @brief Pomocnik symulacji na komputerze: wstawia gotową ramkę (ustawia flagę gotowości).
     * @param frame Ramka obrazu do opublikowania.
     */
    void injectFrame(const LineFrame& frame);

private:
    const char* clockPad_;    ///< Nazwa pinu zegara CLK kamery.
    const char* siPad_;       ///< Nazwa pinu startu integracji SI.
    uint8_t     adcChannel_;  ///< Numer kanału ADC mierzącego wyjście analogowe kamery.
    LineFrame   frame_{};     ///< Bufor ostatnio zebranej ramki (128 pikseli).
    bool        enabled_ = false; ///< `true`, gdy kamera ma pracować (pobierać ramki).
    bool        ready_   = false; ///< `true`, gdy dostępna jest nowa ramka do odczytu.
};

} // namespace kitty::rt1062
