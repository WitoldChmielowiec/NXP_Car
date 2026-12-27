#pragma once

#include <cstdint>

namespace kitty {

/// Text-mode OLED display abstraction (I2C SSD1306/SH1106 class panel).
///
/// The driver maps a character grid onto the 128x64 panel using a 6x8 font:
/// 21 columns x 8 rows (8 rows x 8 px = 64 px tall).
class IDisplay {
public:
    virtual ~IDisplay() = default;

    static constexpr uint8_t kWidth   = 128;
    static constexpr uint8_t kHeight  = 64;
    static constexpr uint8_t kColumns = 21;
    static constexpr uint8_t kRows    = 8;

    virtual void init() = 0;
    virtual void clear() = 0;
    /// Moves the text cursor to (column, row). Clamped to the grid.
    virtual void setCursor(uint8_t column, uint8_t row) = 0;
    /// Writes a NUL-terminated string at the cursor; '\n' moves to the start of
    /// the next row; text wraps at kColumns.
    virtual void print(const char* text) = 0;
    /// Flushes the text buffer to the panel over I2C.
    virtual void show() = 0;
};

} // namespace kitty
