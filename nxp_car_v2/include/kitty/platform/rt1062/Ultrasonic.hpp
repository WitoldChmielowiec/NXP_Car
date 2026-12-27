#pragma once

#include "kitty/hal/IUltrasonic.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/// HC-SR04 class ultrasonic sensor. STUB.
/// TODO(hw): TRIG GPIO pulse + ECHO edge interrupt (GPT/QuadTimer timestamping),
///           periodic trigger from a timer, timeout -> kNoEcho.
class Ultrasonic final : public IUltrasonic {
public:
    Ultrasonic(const char* triggerPad, const char* echoPad);

    void     init() override;
    bool     isReady() const override;
    uint16_t getDistanceMm() override;

    /// Host-simulation helper: publishes a new distance measurement.
    void injectDistance(uint16_t distanceMm);

private:
    const char* triggerPad_;
    const char* echoPad_;
    uint16_t    distanceMm_ = kNoEcho;
    bool        ready_      = false;
};

} // namespace kitty::rt1062
