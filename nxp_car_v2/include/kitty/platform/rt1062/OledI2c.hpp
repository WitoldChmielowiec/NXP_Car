#pragma once

#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/II2c.hpp"

#include <array>
#include <cstdint>

namespace kitty::rt1062 {

/// Complete SSD1306-class OLED driver over I2C (128x64, 6x8 font, 21x8 text grid).
///
/// Everything except the physical I2C transfer is implemented here:
///  - panel init sequence (SSD1306 128x64),
///  - text grid (cursor, wrapping, newline),
///  - 5x7 font rendering into a 1024-byte framebuffer,
///  - page-addressed flush via II2c.
///
/// Wiring: LPI2C1, SCL = GPIO_AD_B1_00, SDA = GPIO_AD_B1_01, address 0x3C (or 0x3D).
class OledI2c final : public IDisplay {
public:
    using Framebuffer = std::array<uint8_t, kWidth * kHeight / 8>;

    OledI2c(II2c& bus, uint8_t i2cAddress = 0x3C);

    void init() override;
    void clear() override;
    void setCursor(uint8_t column, uint8_t row) override;
    void print(const char* text) override;
    /// Renders the text grid into the framebuffer and flushes all 8 pages over I2C.
    void show() override;

    const Framebuffer& framebuffer() const { return framebuffer_; }
    uint8_t            i2cAddress() const { return address_; }
    /// Text buffer content of one row (for host tests/debugging).
    const char*        rowText(uint8_t row) const;

private:
    void putChar(char c);
    void renderText();
    bool sendCommands(const uint8_t* commands, std::size_t length);

    II2c&       bus_;
    uint8_t     address_;
    std::array<std::array<char, kColumns + 1>, kRows> buffer_{};
    Framebuffer framebuffer_{};
    uint8_t     column_ = 0;
    uint8_t     row_    = 0;
};

} // namespace kitty::rt1062
