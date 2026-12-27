#pragma once

#include "kitty/hal/IDisplay.hpp"

#include <array>
#include <cstdint>

namespace kitty::rt1062 {

/// I2C OLED display (SSD1306/SH1106 class) on LPI2C1.
///
/// The text-grid logic (cursor, wrapping, newline) is fully implemented so the
/// menu works in host builds. Only the I2C transfer is a TODO:
///   TODO(hw): init panel registers, render the text grid to a 128x64
///             framebuffer with a 6x8 font and flush it over LPI2C1
///             (SCL = GPIO_AD_B1_00, SDA = GPIO_AD_B1_01, 400 kHz).
class OledI2c final : public IDisplay {
public:
    OledI2c(const char* sclPad, const char* sdaPad, uint8_t i2cAddress = 0x3C);

    void init() override;
    void clear() override;
    void setCursor(uint8_t column, uint8_t row) override;
    void print(const char* text) override;
    void show() override;

    /// Returns the text buffer content of one row (for host tests/debugging).
    const char* rowText(uint8_t row) const;

private:
    void putChar(char c);

    const char* sclPad_;
    const char* sdaPad_;
    uint8_t     address_;
    std::array<std::array<char, kColumns + 1>, kRows> buffer_{};
    uint8_t     column_ = 0;
    uint8_t     row_    = 0;
};

} // namespace kitty::rt1062
