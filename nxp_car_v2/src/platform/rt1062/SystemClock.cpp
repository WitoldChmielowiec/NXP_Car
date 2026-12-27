#include "kitty/platform/rt1062/SystemClock.hpp"

namespace kitty::rt1062 {

uint32_t SystemClock::millis() {
    return millis_;
}

uint32_t SystemClock::micros() {
    return millis_ * 1000u;
}

void SystemClock::delayMs(uint32_t ms) {
    // TODO(hw): replace with a SysTick based wait (or WFI) once SysTick is wired.
    advanceMs(ms);
}

void SystemClock::onSysTick() {
    millis_ = millis_ + 1u;
}

void SystemClock::advanceMs(uint32_t ms) {
    millis_ += ms;
}

} // namespace kitty::rt1062
