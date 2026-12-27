#pragma once

#include <cstddef>
#include <cstdint>

namespace kitty {

/// Asynchronous serial port. RX is interrupt-driven and forwarded to a callback.
class IUart {
public:
    using RxCallback = void (*)(void* context, uint8_t byte);

    virtual ~IUart() = default;

    virtual void init() = 0;
    virtual void write(uint8_t byte) = 0;
    virtual void write(const uint8_t* data, std::size_t length) = 0;
    virtual void setRxCallback(RxCallback callback, void* context) = 0;
};

} // namespace kitty
