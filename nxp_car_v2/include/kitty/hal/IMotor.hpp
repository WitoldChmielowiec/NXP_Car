#pragma once

namespace kitty {

/// Single brushed drive motor behind an H-bridge (no encoder).
class IMotor {
public:
    virtual ~IMotor() = default;

    virtual void init() = 0;
    /// Signed power in range [-1.0, +1.0]; positive = forward, 0 = coast.
    virtual void setPower(float power) = 0;
    virtual void brake() = 0;
    virtual void setEnabled(bool enabled) = 0;
    virtual float power() const = 0;
    virtual bool enabled() const = 0;
};

} // namespace kitty
