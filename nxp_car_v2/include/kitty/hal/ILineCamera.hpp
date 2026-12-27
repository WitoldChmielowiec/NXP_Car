#pragma once

#include "kitty/Types.hpp"

namespace kitty {

/// Line-scan camera (128 pixels, SI + CLK + analog output sampled by an ADC).
///
/// A hardware timer interrupt generates CLK/SI and triggers ADC conversions for
/// every pixel. When a full frame is collected the driver raises isFrameReady();
/// the main loop reads it with readFrame().
class ILineCamera {
public:
    virtual ~ILineCamera() = default;

    virtual void init() = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual bool isFrameReady() const = 0;
    /// Copies the latest complete frame into `out` and clears the ready flag.
    /// Returns false if no new frame is available.
    virtual bool readFrame(LineFrame& out) = 0;
    /// Raw access to the driver's internal frame buffer (no copy).
    virtual const LineFrame& frame() const = 0;
};

} // namespace kitty
