#include "kitty/platform/rt1062/Ultrasonic.hpp"

namespace kitty::rt1062 {

Ultrasonic::Ultrasonic(const char* triggerPad, const char* echoPad)
    : triggerPad_(triggerPad), echoPad_(echoPad) {}

void Ultrasonic::init() {
    // TODO(hw): configure TRIG output and ECHO edge interrupt (GPT/QuadTimer
    //           timestamping), periodic trigger timer, timeout -> kNoEcho.
    distanceMm_ = kNoEcho;
    ready_      = false;
}

bool Ultrasonic::isReady() const {
    return ready_;
}

uint16_t Ultrasonic::getDistanceMm() {
    ready_ = false;
    return distanceMm_;
}

void Ultrasonic::injectDistance(uint16_t distanceMm) {
    distanceMm_ = distanceMm;
    ready_      = true;
}

} // namespace kitty::rt1062
