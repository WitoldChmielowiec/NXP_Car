#pragma once

#include "kitty/hal/IGpio.hpp"

namespace kitty::rt1062 {

/// RT1062 GPIO line. STUB: stores the output state in software.
/// TODO(hw): configure IOMUXC pad mux + GPIO direction/pull-up and use the
///           GPIOx->DR / DR_SET / DR_CLEAR / PSR registers.
class Gpio final : public IGpio {
public:
    explicit Gpio(const char* padName, bool output = false, bool pullUp = false);

    void init() override;
    void write(bool high) override;
    bool read() override;
    void toggle() override;

    /// Host-simulation helper: sets the level seen by read().
    void simulateInput(bool high) { inputLevel_ = high; }

private:
    const char* padName_;
    bool output_;
    bool pullUp_;
    bool outputLevel_ = false;
    bool inputLevel_  = true; // pull-up default (buttons are active low)
};

} // namespace kitty::rt1062
