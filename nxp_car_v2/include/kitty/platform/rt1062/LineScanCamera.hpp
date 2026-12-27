#pragma once

#include "kitty/hal/ILineCamera.hpp"

#include <cstdint>

namespace kitty::rt1062 {

/// Line-scan camera driver for the RT1062. STUB.
///
/// Real implementation needs:
///  - timer (QuadTimer or PIT/FlexPWM) generating the CLK/SI state machine,
///  - 12-bit ADC (ADC1/ADC2) sampling the camera analog output once per pixel,
///  - interrupt safe double buffering (ISR writes, main loop reads).
///
/// TODO(hw): port the old MKV NXP_Camera state machine (SI/CLK timing at the
///           configured frequency) to the RT1062 timer + ADC peripherals.
class LineScanCamera final : public ILineCamera {
public:
    LineScanCamera(const char* clockPad, const char* siPad, uint8_t adcChannel);

    void init() override;
    void start() override;
    void stop() override;
    bool isFrameReady() const override;
    bool readFrame(LineFrame& out) override;
    const LineFrame& frame() const override { return frame_; }

    /// Host-simulation helper: publishes a completed frame (sets ready flag).
    void injectFrame(const LineFrame& frame);

private:
    const char* clockPad_;
    const char* siPad_;
    uint8_t     adcChannel_;
    LineFrame   frame_{};
    bool        enabled_ = false;
    bool        ready_   = false;
};

} // namespace kitty::rt1062
