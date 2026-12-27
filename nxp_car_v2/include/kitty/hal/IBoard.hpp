#pragma once

#include "kitty/Types.hpp"
#include "kitty/hal/IClock.hpp"
#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/IGpio.hpp"
#include "kitty/hal/ILineCamera.hpp"
#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IServo.hpp"
#include "kitty/hal/IUltrasonic.hpp"
#include "kitty/hal/IUart.hpp"

namespace kitty {

/// Abstract board: gives the application access to every peripheral through
/// HAL interfaces. Implemented by rt1062::Board (real firmware) and
/// sim::SimBoard (host simulator / tests).
class IBoard {
public:
    virtual ~IBoard() = default;

    /// One-time hardware initialization.
    virtual void init() = 0;

    virtual IClock&      clock()                     = 0;
    virtual IUart&       uart()                      = 0;
    virtual IDisplay&    display()                   = 0;
    virtual ILineCamera& camera(CameraSlot slot)     = 0;
    virtual IMotor&      motor()                     = 0;
    virtual IServo&      servo()                     = 0;
    virtual IUltrasonic& ultrasonic()                = 0;
    virtual IGpio&       button(ButtonId id)         = 0;
    virtual IGpio&       statusLed()                 = 0;
};

} // namespace kitty
