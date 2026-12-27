#pragma once

#include <cstdint>

namespace kitty {

/// Monotonic time base. On RT1062 backed by SysTick; on host by a software counter.
class IClock {
public:
    virtual ~IClock() = default;

    virtual uint32_t millis() = 0;
    virtual uint32_t micros() = 0;
    virtual void     delayMs(uint32_t ms) = 0;
};

} // namespace kitty
