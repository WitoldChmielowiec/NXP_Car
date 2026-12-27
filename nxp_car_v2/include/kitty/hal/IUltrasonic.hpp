#pragma once

#include <cstdint>

namespace kitty {

/// Non-blocking ultrasonic distance sensor (HC-SR04 class).
class IUltrasonic {
public:
    static constexpr uint16_t kNoEcho = 0xFFFF;

    virtual ~IUltrasonic() = default;

    virtual void init() = 0;
    /// True when a new measurement (or timeout) is available.
    virtual bool isReady() const = 0;
    /// Latest distance in millimeters; kNoEcho when the echo timed out.
    /// Consumes the ready flag.
    virtual uint16_t getDistanceMm() = 0;
};

} // namespace kitty
