#pragma once

namespace kitty {

/// Steering servo. Position is normalized to [-1.0, +1.0] (0 = centered).
class IServo {
public:
    virtual ~IServo() = default;

    virtual void init() = 0;
    /// Signed normalized position in [-1.0, +1.0]; sign convention is per-mechanics.
    virtual void setPosition(float normalized) = 0;
    virtual void center() = 0;
    virtual void disable() = 0;
    virtual float position() const = 0;
};

} // namespace kitty
