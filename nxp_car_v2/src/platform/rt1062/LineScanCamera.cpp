#include "kitty/platform/rt1062/LineScanCamera.hpp"

namespace kitty::rt1062 {

LineScanCamera::LineScanCamera(const char* clockPad, const char* siPad, uint8_t adcChannel)
    : clockPad_(clockPad), siPad_(siPad), adcChannel_(adcChannel) {}

void LineScanCamera::init() {
    // TODO(hw): configure CLK/SI GPIO + ADC channel (adcChannel_) + timer
    //           interrupt driving the 128-pixel acquisition state machine.
    frame_.fill(0);
    enabled_ = false;
    ready_   = false;
}

void LineScanCamera::start() {
    enabled_ = true;
}

void LineScanCamera::stop() {
    enabled_ = false;
    ready_   = false;
}

bool LineScanCamera::isFrameReady() const {
    return ready_;
}

bool LineScanCamera::readFrame(LineFrame& out) {
    if (!ready_) return false;
    out    = frame_;
    ready_ = false;
    return true;
}

void LineScanCamera::injectFrame(const LineFrame& frame) {
    frame_ = frame;
    ready_ = true;
}

} // namespace kitty::rt1062
