#pragma once

#include "kitty/hal/IUart.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/// LPUART port. STUB: discards TX bytes; RX callback is invoked manually via simulateRx().
/// TODO(hw): implement LPUART init (baud, pin mux), TX FIFO write, RX interrupt
///           forwarding bytes to the registered callback.
class Uart final : public IUart {
public:
    Uart(const char* label, uint32_t baudRate);

    void init() override;
    void write(uint8_t byte) override;
    void write(const uint8_t* data, std::size_t length) override;
    void setRxCallback(RxCallback callback, void* context) override;

    /// Host-simulation helper: injects a received byte.
    void simulateRx(uint8_t byte);

private:
    const char* label_;
    uint32_t    baudRate_;
    RxCallback  rxCallback_ = nullptr;
    void*       rxContext_  = nullptr;
};

} // namespace kitty::rt1062
