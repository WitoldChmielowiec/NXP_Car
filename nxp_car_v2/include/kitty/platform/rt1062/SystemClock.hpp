#pragma once

#include "kitty/hal/IClock.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/// RT1062 time base. STUB: software millisecond counter.
/// TODO(hw): drive millis_ from SysTick_Handler (1 ms tick, 600 MHz core clock).
class SystemClock final : public IClock {
public:
    uint32_t millis() override;
    uint32_t micros() override;
    void     delayMs(uint32_t ms) override;

    /// Hook for the SysTick interrupt (or host simulation) to advance the clock.
    void onSysTick();
    void advanceMs(uint32_t ms);

private:
    volatile uint32_t millis_ = 0;
};

} // namespace kitty::rt1062
