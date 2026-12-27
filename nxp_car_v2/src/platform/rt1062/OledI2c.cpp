#include "kitty/platform/rt1062/OledI2c.hpp"

#include <algorithm>

namespace kitty::rt1062 {

OledI2c::OledI2c(const char* sclPad, const char* sdaPad, uint8_t i2cAddress)
    : sclPad_(sclPad), sdaPad_(sdaPad), address_(i2cAddress) {}

void OledI2c::init() {
    // TODO(hw): init LPI2C1 (SCL = sclPad_, SDA = sdaPad_, 400 kHz) and send
    //           the panel init sequence to address_ (SSD1306/SH1106 class).
    clear();
    show();
}

void OledI2c::clear() {
    for (auto& row : buffer_) {
        row.fill(' ');
        row[kColumns] = '\0';
    }
    column_ = 0;
    row_    = 0;
}

void OledI2c::setCursor(uint8_t column, uint8_t row) {
    column_ = std::min<uint8_t>(column, kColumns - 1);
    row_    = std::min<uint8_t>(row, kRows - 1);
}

void OledI2c::print(const char* text) {
    if (text == nullptr) return;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p == '\n') {
            column_ = 0;
            row_    = static_cast<uint8_t>(std::min<uint8_t>(row_ + 1, kRows - 1));
        } else {
            putChar(*p);
        }
    }
}

void OledI2c::putChar(char c) {
    if (column_ >= kColumns) {
        column_ = 0;
        row_    = static_cast<uint8_t>((row_ + 1) % kRows);
    }
    buffer_[row_][column_] = c;
    ++column_;
}

void OledI2c::show() {
    // TODO(hw): render buffer_ into a 128x64 framebuffer using a 6x8 font and
    //           flush it to the panel over LPI2C1 (page addressing, I2C DMA).
    // Text-grid state is kept ready in buffer_ so the menu logic works on host.
}

const char* OledI2c::rowText(uint8_t row) const {
    if (row >= kRows) return nullptr;
    return buffer_[row].data();
}

} // namespace kitty::rt1062
