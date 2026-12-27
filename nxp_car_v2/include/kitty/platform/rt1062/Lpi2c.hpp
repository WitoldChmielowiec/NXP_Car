#pragma once

#include "kitty/hal/II2c.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/// LPI2C1 master (OLED on GPIO_AD_B1_00 SCL / GPIO_AD_B1_01 SDA, 400 kHz).
/// STUB: accepts writes and returns true; TODO(hw) implement the real transfer.
/// See docs/DRIVERS.md for the SDK integration steps.
class Lpi2c final : public II2c {
public:
    Lpi2c(const char* sclPad, const char* sdaPad, uint32_t speedHz = 400000);

    void init() override;
    bool write(uint8_t address, const uint8_t* data, std::size_t length) override;

    const char* sclPad() const { return sclPad_; }
    const char* sdaPad() const { return sdaPad_; }
    uint32_t    speedHz() const { return speedHz_; }

private:
    const char* sclPad_;
    const char* sdaPad_;
    uint32_t    speedHz_;
};

} // namespace kitty::rt1062
