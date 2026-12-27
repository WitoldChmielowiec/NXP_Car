/**
 * @file Types.hpp
 * @brief Podstawowe typy wspólne całego projektu `kitty`: klatka kamery liniowej, osie, gniazda i przyciski.
 *
 * W prostych słowach:
 * Ten plik zbiera najprostsze „słowniczki” używane przez resztę programu. Mówi, że jedna
 * klatka kamery liniowej ma 128 pikseli, że mamy dwie kamery w gniazdach A i B oraz jak
 * nazywają się cztery przyciski na płytce. Dzięki temu wszystkie moduły używają tych samych nazw i typów.
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace kitty {

/// Rozdzielczość kamery liniowej (128 pikseli — ten sam model co w starym aucie).
inline constexpr std::size_t kLineCameraPixels = 128;
/// Pojedyncza klatka kamery liniowej: 128 próbek jasności (16-bitowych).
using LineFrame = std::array<uint16_t, kLineCameraPixels>;

/**
 * @enum CameraAxis
 * @brief Fizyczna orientacja zamontowania kamery (pozioma, pionowa lub jeszcze niepotwierdzona).
 *
 * W prostych słowach:
 * Określa, jak kamera leży na samochodzie. Dopóki nie jest to potwierdzone, używamy wartości
 * `Unknown`, która pozwala śledzić linię, ale nie jest preferowaną kamerą poziomą.
 */
enum class CameraAxis : uint8_t {
    Horizontal, ///< Kamera ustawiona poziomo (preferowana do śledzenia linii).
    Vertical,   ///< Kamera ustawiona pionowo.
    Unknown,    ///< Orientacja jeszcze niepotwierdzona (bezpieczny stan domyślny).
};

/**
 * @enum CameraSlot
 * @brief Gniazda, do których można podłączyć dwie kamery samochodu.
 *
 * W prostych słowach:
 * Każda kamera podłączona jest do jednego z dwóch gniazd oznaczonych literami A i B.
 */
enum class CameraSlot : uint8_t {
    A = 0, ///< Gniazdo pierwszej kamery (indeks 0).
    B = 1, ///< Gniazdo drugiej kamery (indeks 1).
};
/// Liczba kamer podłączonych do samochodu.
inline constexpr std::size_t kCameraCount = 2;

/**
 * @brief Zamienia gniazdo kamery (`CameraSlot`) na indeks tablicy.
 * @param slot Gniazdo kamery.
 * @return Liczbowy indeks gniazda (0 dla A, 1 dla B).
 */
inline constexpr std::size_t cameraIndex(CameraSlot slot) {
    return static_cast<std::size_t>(slot);
}

/**
 * @enum ButtonId
 * @brief Identyfikatory czterech przycisków na płytce sterownika.
 *
 * W prostych słowach:
 * Każdy z czterech przycisków ma swoją nazwę: strona, plus, minus i start (RUN).
 */
enum class ButtonId : uint8_t {
    Page,  ///< Przycisk przełączania strony/pozycji menu.
    Plus,  ///< Przycisk zwiększania wartości.
    Minus, ///< Przycisk zmniejszania wartości.
    Run,   ///< Przycisk uruchomienia przejazdu (RUN).
};

} // namespace kitty
