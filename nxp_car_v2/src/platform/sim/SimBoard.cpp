/**
 * @file SimBoard.cpp
 * @brief Implementacja symulowanej płyty `SimBoard` — spinanie peryferiów i pomocniki symulacji.
 *
 * W prostych słowach:
 * Ten plik „składa” symulowane autko w całość: tworzy wyświetlacz na wirtualnym I2C,
 * inicjalizuje kamery, silnik, serwo i czujnik oraz udostępnia proste funkcje do wstrzykiwania
 * danych z testów (klatki obrazu, naciśnięcia przycisków, odległości, bajtów UART).
 */

#include "kitty/platform/sim/SimBoard.hpp"

namespace kitty::sim {

/**
 * @brief Konstruktor płyty symulacyjnej — podłącza wyświetlacz OLED do magistrali I2C pod adresem 0x3C.
 */
SimBoard::SimBoard() : display_(i2c_, 0x3C) {}

/**
 * @brief Inicjalizuje wszystkie symulowane peryferia.
 *
 * W prostych słowach:
 * Przygotowuje wyświetlacz, obie kamery (i je uruchamia), silnik, serwo oraz czujnik odległości,
 * żeby firmware mógł od razu z nich korzystać.
 */
void SimBoard::init() {
    display_.init();
    camA_.init();
    camB_.init();
    camA_.start();
    camB_.start();
    motor_.init();
    servo_.init();
    ultrasonic_.init();
}

/**
 * @brief Wybiera kamerę na podstawie gniazda.
 * @param slot Gniazdo kamery (`CameraSlot::A` lub `B`).
 * @return Referencja do `camA_` dla gniazda A, w przeciwnym razie do `camB_`.
 */
ILineCamera& SimBoard::camera(CameraSlot slot) {
    return slot == CameraSlot::A ? static_cast<ILineCamera&>(camA_)
                                 : static_cast<ILineCamera&>(camB_);
}

/**
 * @brief Zwraca linię GPIO przycisku o podanym identyfikatorze.
 * @param id Identyfikator przycisku.
 * @return Referencja do odpowiedniego obiektu `SimGpio` (nieznane ID trafia do `buttonRun_`).
 */
IGpio& SimBoard::button(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

/**
 * @brief Zwraca symulowaną kamerę wskazanego gniazda jako `SimCamera`.
 * @param slot Gniazdo kamery.
 * @return Referencja do `camA_` dla gniazda A, w przeciwnym razie do `camB_`.
 */
SimCamera& SimBoard::simCamera(CameraSlot slot) {
    return slot == CameraSlot::A ? camA_ : camB_;
}

/**
 * @brief Zwraca symulowane GPIO wskazanego przycisku jako `SimGpio`.
 * @param id Identyfikator przycisku.
 * @return Referencja do odpowiedniego obiektu `SimGpio` (nieznane ID trafia do `buttonRun_`).
 */
SimGpio& SimBoard::buttonGpio(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

/**
 * @brief Wstrzykuje klatkę obrazu do wybranej kamery.
 * @param slot Gniazdo kamery.
 * @param frame Klatka do podania firmware'owi.
 *
 * W prostych słowach:
 * Podkłada testowy obraz toru pod wskazaną kamerę, jakby czujnik właśnie go zarejestrował.
 */
void SimBoard::injectFrame(CameraSlot slot, const LineFrame& frame) {
    simCamera(slot).injectFrame(frame);
}

/**
 * @brief Wciska przycisk o podanym identyfikatorze.
 * @param id Identyfikator przycisku.
 *
 * W prostych słowach:
 * Ustawia linię przycisku w stan niski (przyciski są aktywne nisko), symulując palec na klawiszu.
 */
void SimBoard::pressButton(ButtonId id) {
    buttonGpio(id).setPressed(true);
}

/**
 * @brief Puszcza przycisk o podanym identyfikatorze.
 * @param id Identyfikator przycisku.
 *
 * W prostych słowach:
 * Przywraca linię przycisku do stanu wysokiego, czyli „podnosi palec z klawisza”.
 */
void SimBoard::releaseButton(ButtonId id) {
    buttonGpio(id).setPressed(false);
}

/**
 * @brief Wstrzykuje odległość z czujnika ultradźwiękowego.
 * @param distanceMm Zmierzona odległość [mm].
 */
void SimBoard::injectDistance(uint16_t distanceMm) {
    ultrasonic_.injectDistance(distanceMm);
}

/**
 * @brief Wstrzykuje odebrany bajt UART do firmware'u.
 * @param byte Bajt przychodzący z zewnątrz (np. komenda z terminala).
 */
void SimBoard::injectUart(uint8_t byte) {
    uart_.injectRx(byte);
}

/**
 * @brief Przesuwa symulowany zegar do przodu.
 * @param ms Liczba milisekund do dodania.
 */
void SimBoard::advanceMs(uint32_t ms) {
    clock_.advanceMs(ms);
}

} // namespace kitty::sim
