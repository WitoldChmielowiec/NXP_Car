#include "kitty/platform/sim/SimBoard.hpp"

namespace kitty::sim {

SimBoard::SimBoard() : display_(i2c_, 0x3C) {}

void SimBoard::init() {
    display_.init();
    camA_.init();
    camB_.init();
    camA_.start();
    camB_.start();
    motor_.init();
    servo_.init();
    ultrasonic_.init();
}

ILineCamera& SimBoard::camera(CameraSlot slot) {
    return slot == CameraSlot::A ? static_cast<ILineCamera&>(camA_)
                                 : static_cast<ILineCamera&>(camB_);
}

IGpio& SimBoard::button(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

SimCamera& SimBoard::simCamera(CameraSlot slot) {
    return slot == CameraSlot::A ? camA_ : camB_;
}

SimGpio& SimBoard::buttonGpio(ButtonId id) {
    switch (id) {
        case ButtonId::Page:
            return buttonPage_;
        case ButtonId::Plus:
            return buttonPlus_;
        case ButtonId::Minus:
            return buttonMinus_;
        case ButtonId::Run:
        default:
            return buttonRun_;
    }
}

void SimBoard::injectFrame(CameraSlot slot, const LineFrame& frame) {
    simCamera(slot).injectFrame(frame);
}

void SimBoard::pressButton(ButtonId id) {
    buttonGpio(id).setPressed(true);
}

void SimBoard::releaseButton(ButtonId id) {
    buttonGpio(id).setPressed(false);
}

void SimBoard::injectDistance(uint16_t distanceMm) {
    ultrasonic_.injectDistance(distanceMm);
}

void SimBoard::injectUart(uint8_t byte) {
    uart_.injectRx(byte);
}

void SimBoard::advanceMs(uint32_t ms) {
    clock_.advanceMs(ms);
}

} // namespace kitty::sim
