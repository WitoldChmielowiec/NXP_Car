#include "kitty/platform/rt1062/Gpio.hpp"

namespace kitty::rt1062 {

Gpio::Gpio(const char* padName, bool output, bool pullUp)
    : padName_(padName), output_(output), pullUp_(pullUp), inputLevel_(pullUp) {}

void Gpio::init() {
    // TODO(hw): set IOMUXC pad mux to GPIO, configure direction and pull-up,
    //           clear/set output data register as needed.
}

void Gpio::write(bool high) {
    if (!output_) return;
    outputLevel_ = high;
    // TODO(hw): drive the pad through GPIOx->DR / DR_SET / DR_CLEAR.
}

bool Gpio::read() {
    // TODO(hw): read GPIOx->PSR for input pads.
    return output_ ? outputLevel_ : inputLevel_;
}

void Gpio::toggle() {
    write(!outputLevel_);
}

} // namespace kitty::rt1062
