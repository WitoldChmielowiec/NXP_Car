#include "kitty/app/Telemetry.hpp"

#include <algorithm>

namespace kitty {

Telemetry::Telemetry(IUart& uart, Params& params, CommandListener* listener)
    : uart_(uart), params_(params), listener_(listener) {}

void Telemetry::init() {
    // Board::init() already initialized the UART; here we only hook the RX interrupt.
    uart_.setRxCallback(&Telemetry::rxCallbackStatic, this);
}

void Telemetry::rxCallbackStatic(void* context, uint8_t byte) {
    static_cast<Telemetry*>(context)->handleCommand(byte);
}

void Telemetry::send(const TelemetryFrame& frame) {
    // TelemetryFrame is packed (static_assert in the header) and both ARM Cortex-M7
    // and x86 are little-endian, so the struct can be sent byte-wise as-is.
    uart_.write(reinterpret_cast<const uint8_t*>(&frame), sizeof(frame));
}

void Telemetry::handleCommand(uint8_t byte) {
    if (!params_.uartEnabled) return;

    auto addClamped = [](float& field, float delta, float lo, float hi) {
        field = std::clamp(field + delta, lo, hi);
    };

    switch (static_cast<char>(byte)) {
        // Race control -> forwarded to the Car
        case 'r':
            if (listener_ != nullptr) listener_->onStartRequested();
            break;
        case 's':
            if (listener_ != nullptr) listener_->onStopRequested();
            break;
        case 'x':
            if (listener_ != nullptr) listener_->onResetRequested();
            break;

        // Live tuning
        case '+':
            addClamped(params_.targetThrottle, 0.05f, 0.0f, 1.0f);
            break;
        case '-':
            addClamped(params_.targetThrottle, -0.05f, 0.0f, 1.0f);
            break;

        case 'e':
            addClamped(params_.servoDivider, 0.5f, 1.0f, 100.0f);
            break;
        case 'f':
            addClamped(params_.servoDivider, -0.5f, 1.0f, 100.0f);
            break;

        case 'g':
            addClamped(params_.steeringTrim, 0.05f, -1.0f, 1.0f);
            break;
        case 'h':
            addClamped(params_.steeringTrim, -0.05f, -1.0f, 1.0f);
            break;

        case 'k':
            addClamped(params_.lineFilterAlpha, 0.05f, 0.01f, 1.0f);
            break;
        case 'l':
            addClamped(params_.lineFilterAlpha, -0.05f, 0.01f, 1.0f);
            break;

        case 'a':
            addClamped(params_.cornerSpeedGain, 0.002f, 0.0f, 0.1f);
            break;
        case 'b':
            addClamped(params_.cornerSpeedGain, -0.002f, 0.0f, 0.1f);
            break;

        case '9':
            addClamped(params_.patternCorrelationThreshold, 0.01f, 0.0f, 1.0f);
            break;
        case '0':
            addClamped(params_.patternCorrelationThreshold, -0.01f, 0.0f, 1.0f);
            break;

        case '!':
            addClamped(params_.crossingsBrightnessMultiplier, 0.05f, 0.1f, 5.0f);
            break;
        case '@':
            addClamped(params_.crossingsBrightnessMultiplier, -0.05f, 0.1f, 5.0f);
            break;

        case 't':
            params_.telemetryEnabled = !params_.telemetryEnabled;
            break;

        default:
            break;
    }
}

} // namespace kitty
