#pragma once

#include "kitty/Params.hpp"
#include "kitty/algorithms/CameraFusion.hpp"
#include "kitty/algorithms/DriveController.hpp"
#include "kitty/app/Menu.hpp"
#include "kitty/app/Telemetry.hpp"
#include "kitty/hal/IClock.hpp"
#include "kitty/hal/IMotor.hpp"
#include "kitty/hal/IServo.hpp"
#include "kitty/hal/IUart.hpp"
#include "kitty/platform/rt1062/Board.hpp"

#include <cstdint>

namespace kitty {

/// Top-level application orchestrator (the new "Kitty").
///
/// init() configures the board; proc() is called forever from main():
///   1. poll menu (OLED) and check for a run request,
///   2. poll both cameras and feed CameraFusion,
///   3. when running: DriveController -> servo + motor,
///   4. send binary telemetry.
class Car final : public CommandListener {
public:
    explicit Car(rt1062::Board& board);

    void init();
    void proc();

    void start(uint32_t nowMs);
    void stop();
    void reset();

    bool          isRunning() const { return running_; }
    Params&       params() { return params_; }
    const Params& params() const { return params_; }

    // CommandListener (UART 'r' / 's' / 'x')
    void onStartRequested() override;
    void onStopRequested() override;
    void onResetRequested() override;

private:
    void pollCameras(uint32_t nowMs);
    void readDistance();
    void sendTelemetry(uint32_t nowMs);
    TelemetryFrame buildTelemetryFrame(uint32_t nowMs) const;

    rt1062::Board&  board_;
    Params          params_{};
    CameraFusion    fusion_;
    DriveController drive_;
    Menu            menu_;
    Telemetry       telemetry_;

    bool     initialized_      = false;
    bool     running_          = false;
    uint32_t raceStartMs_      = 0;
    uint32_t lastTelemetryMs_  = 0;
    uint16_t lastDistanceMm_   = 0xFFFF;
    bool     pendingStart_     = false;
    bool     pendingStop_      = false;
    bool     pendingReset_     = false;
};

} // namespace kitty
