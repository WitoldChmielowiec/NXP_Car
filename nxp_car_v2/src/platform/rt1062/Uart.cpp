#include "kitty/platform/rt1062/Uart.hpp"

namespace kitty::rt1062 {

Uart::Uart(const char* label, uint32_t baudRate)
    : label_(label), baudRate_(baudRate) {}

void Uart::init() {
    // TODO(hw): init LPUART (clock, baudRate_, pin mux, TX FIFO, RX interrupt).
}

void Uart::write(uint8_t byte) {
    (void)byte;
    // TODO(hw): push byte into the LPUART TX FIFO (or DMA channel).
}

void Uart::write(const uint8_t* data, std::size_t length) {
    if (data == nullptr) return;
    for (std::size_t i = 0; i < length; ++i) write(data[i]);
}

void Uart::setRxCallback(RxCallback callback, void* context) {
    rxCallback_ = callback;
    rxContext_  = context;
}

void Uart::simulateRx(uint8_t byte) {
    if (rxCallback_ != nullptr) rxCallback_(rxContext_, byte);
}

} // namespace kitty::rt1062
