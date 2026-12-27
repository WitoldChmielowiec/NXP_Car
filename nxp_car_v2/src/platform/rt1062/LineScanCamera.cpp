/**
 * @file LineScanCamera.cpp
 * @brief Implementacja zaślepki sterownika kamery liniowej dla RT1062.
 *
 * W prostych słowach:
 * Póki nie ma prawdziwego sterowania pinami CLK/SI i przetwornikiem ADC, ta klasa
 * tylko pamięta piny, kanał ADC i gotową ramkę obrazu oraz pozwala w symulacji
 * „wstrzyknąć” ramkę, żeby reszta programu mogła działać.
 */
#include "kitty/platform/rt1062/LineScanCamera.hpp"

namespace kitty::rt1062 {

/**
 * @brief Zapisuje piny CLK/SI oraz numer kanału ADC.
 * @param clockPad Nazwa pinu zegara CLK.
 * @param siPad Nazwa pinu startu integracji SI.
 * @param adcChannel Numer kanału ADC kamery.
 */
LineScanCamera::LineScanCamera(const char* clockPad, const char* siPad, uint8_t adcChannel)
    : clockPad_(clockPad), siPad_(siPad), adcChannel_(adcChannel) {}

/**
 * @brief Przygotowuje kamerę do pracy.
 *
 * W prostych słowach:
 * Zeruje bufor ramki i wyłącza gotowość — kamera jest wyłączona do czasu wywołania `start()`.
 * @todo(hw) Skonfigurować piny CLK/SI jako GPIO, kanał ADC (`adcChannel_`) oraz przerwanie
 *       timera napędzające automat stanów akwizycji 128 pikseli.
 */
void LineScanCamera::init() {
    // TODO(hw): skonfigurować CLK/SI GPIO + kanał ADC (adcChannel_) + przerwanie timera
    //           napędzające automat stanów akwizycji 128 pikseli.
    frame_.fill(0);
    enabled_ = false;
    ready_   = false;
}

/** @brief Włącza pracę kamery (flaga `enabled_`). */
void LineScanCamera::start() {
    enabled_ = true;
}

/** @brief Zatrzymuje kamerę i czyści flagę gotowości ramki. */
void LineScanCamera::stop() {
    enabled_ = false;
    ready_   = false;
}

/** @brief Zwraca `true`, jeśli w buforze jest nowa ramka gotowa do odczytu. */
bool LineScanCamera::isFrameReady() const {
    return ready_;
}

/**
 * @brief Kopiuje gotową ramkę do `out` i zeruje flagę gotowości.
 * @param out Bufor, do którego zostanie skopiowany obraz 128 pikseli.
 * @return `true`, jeśli ramka była dostępna; `false`, gdy brak nowych danych.
 *
 * W prostych słowach:
 * Program zabiera gotowy obrazek, a sterownik od razu zaznacza, że następny jeszcze nie przyszedł.
 */
bool LineScanCamera::readFrame(LineFrame& out) {
    if (!ready_) return false;
    out    = frame_;
    ready_ = false;
    return true;
}

/**
 * @brief Publikuje gotową ramkę (pomocnik symulacji/testów).
 * @param frame Ramka obrazu do zapisania w buforze.
 *
 * W prostych słowach:
 * Udaje, że kamera właśnie skończyła zbierać obrazek i ustawia flagę gotowości.
 */
void LineScanCamera::injectFrame(const LineFrame& frame) {
    frame_ = frame;
    ready_ = true;
}

} // namespace kitty::rt1062
