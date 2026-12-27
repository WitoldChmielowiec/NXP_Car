#pragma once

#include "kitty/Params.hpp"
#include "kitty/hal/IUart.hpp"

#include <cstdint>

namespace kitty {

/// Callbacks for race-level commands received over UART.
class CommandListener {
public:
    virtual ~CommandListener() = default;

    virtual void onStartRequested() {}
    virtual void onStopRequested() {}
    virtual void onResetRequested() {}
};

/// Binary telemetry frame sent over UART (version 2, little-endian, packed).
///
/// Compared to the old 191-byte frame the encoder/differential fields are gone;
/// both cameras get their own block and the motor/servo outputs are included.
/// Layout (56 bytes):
///   [0]      sync 0xAA
///   [1]      sync 0x55
///   [2]      version (2)
///   [3]      flags: bit0 running, bit1 pattern active, bit2 final stop
///   [4..7]   timestamp [ms]
///   [8..25]  camera A: float position, float filteredPosition, float correlation,
///                       uint32 brightness, uint8 crossings, uint8 valid
///   [26..43] camera B: same layout
///   [44..47] float throttle
///   [48..51] float steering
///   [52..53] uint16 distance [mm] (0xFFFF = no echo)
///   [54]     stop stage (0..3)
///   [55]     reserved (0)
#pragma pack(push, 1)
struct TelemetryFrame {
    uint8_t  sync0         = 0xAA;
    uint8_t  sync1         = 0x55;
    uint8_t  version       = 2;
    uint8_t  flags         = 0;
    uint32_t timestampMs   = 0;

    float    positionA         = 0.0f;
    float    filteredPositionA = 0.0f;
    float    correlationA      = 0.0f;
    uint32_t brightnessA       = 0;
    uint8_t  crossingsA        = 0;
    uint8_t  validA            = 0;

    float    positionB         = 0.0f;
    float    filteredPositionB = 0.0f;
    float    correlationB      = 0.0f;
    uint32_t brightnessB       = 0;
    uint8_t  crossingsB        = 0;
    uint8_t  validB            = 0;

    float    throttle      = 0.0f;
    float    steering      = 0.0f;
    uint16_t distanceMm    = 0xFFFF;
    uint8_t  stopStage     = 0;
    uint8_t  reserved      = 0;
};
#pragma pack(pop)

static_assert(sizeof(TelemetryFrame) == 56, "TelemetryFrame layout must stay 56 bytes");

/// Sends binary telemetry and decodes single-byte ASCII tuning/drive commands.
///
/// Command map (kept compatible with the old car where it makes sense):
///   'r' start race, 's' stop motors, 'x' reset params
///   '+'/'-' targetThrottle +-0.05
///   'e'/'f' servoDivider +-0.5
///   'g'/'h' steeringTrim +-0.05
///   'k'/'l' lineFilterAlpha +-0.05
///   'a'/'b' cornerSpeedGain +-0.002
///   '9'/'0' patternCorrelationThreshold +-0.01
///   '!'/'@' crossingsBrightnessMultiplier +-0.05
///   't'     toggle telemetry on/off
class Telemetry {
public:
    Telemetry(IUart& uart, Params& params, CommandListener* listener = nullptr);

    void init();
    void setListener(CommandListener* listener) { listener_ = listener; }

    /// Sends a telemetry frame as raw bytes.
    void send(const TelemetryFrame& frame);

    /// Handles one received ASCII command byte. Exposed for unit tests.
    void handleCommand(uint8_t byte);

private:
    static void rxCallbackStatic(void* context, uint8_t byte);

    IUart&           uart_;
    Params&          params_;
    CommandListener* listener_;
};

} // namespace kitty
