#include "kitty/platform/rt1062/Lpi2c.hpp"

namespace kitty::rt1062 {

Lpi2c::Lpi2c(const char* sclPad, const char* sdaPad, uint32_t speedHz)
    : sclPad_(sclPad), sdaPad_(sdaPad), speedHz_(speedHz) {}

void Lpi2c::init() {
    // TODO(hw): configure IOMUXC for LPI2C1 SCL/SDA (open drain, pull-ups), set
    //           clock divider for speedHz_, enable LPI2C1 master.
    //           SDK route: LPI2C_MasterInit(...); see docs/DRIVERS.md.
}

bool Lpi2c::write(uint8_t address, const uint8_t* data, std::size_t length) {
    (void)address;
    (void)data;
    (void)length;
    // TODO(hw): LPI2C_MasterStart(..., kLPI2C_Write) + LPI2C_MasterSend() per byte
    //           + LPI2C_MasterStop(); return false on NACK/timeout.
    // STUB: pretend every transfer succeeded so higher layers run on host.
    return true;
}

} // namespace kitty::rt1062
