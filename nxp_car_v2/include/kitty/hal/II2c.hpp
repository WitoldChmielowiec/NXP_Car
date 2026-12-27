#pragma once

#include <cstddef>
#include <cstdint>

namespace kitty {

/// Blocking I2C master interface (LPI2C1 on RT1062).
class II2c {
public:
    virtual ~II2c() = default;

    virtual void init() = 0;
    /// Writes `length` bytes to the 7-bit slave `address`. Returns true on success.
    virtual bool write(uint8_t address, const uint8_t* data, std::size_t length) = 0;
};

} // namespace kitty
