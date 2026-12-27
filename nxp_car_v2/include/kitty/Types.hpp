#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace kitty {

/// Resolution of the line-scan camera (same model as the old car).
inline constexpr std::size_t kLineCameraPixels = 128;
using LineFrame = std::array<uint16_t, kLineCameraPixels>;

/// Physical mounting orientation of a camera. Use Unknown while the board/car
/// orientation is not confirmed; CameraFusion treats an Unknown camera as usable
/// for line tracking but never as the preferred (Horizontal) tracker.
enum class CameraAxis : uint8_t {
    Horizontal,
    Vertical,
    Unknown,
};

/// Two cameras on the car. Slot -> physical camera wiring is defined in Pins.hpp.
enum class CameraSlot : uint8_t {
    A = 0,
    B = 1,
};
inline constexpr std::size_t kCameraCount = 2;

inline constexpr std::size_t cameraIndex(CameraSlot slot) {
    return static_cast<std::size_t>(slot);
}

/// The four on-board menu buttons.
enum class ButtonId : uint8_t {
    Page,
    Plus,
    Minus,
    Run,
};

} // namespace kitty
