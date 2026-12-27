#include "kitty/app/Car.hpp"

#include "kitty/hal/ILineCamera.hpp"
#include "kitty/hal/IUltrasonic.hpp"

namespace kitty {

namespace {
constexpr uint8_t kFlagRunning       = 0x01;
constexpr uint8_t kFlagPatternActive = 0x02;
constexpr uint8_t kFlagStopped       = 0x04;
} // namespace

Car::Car(rt1062::Board& board)
    : board_(board),
      params_(),
      fusion_(params_),
      drive_(params_),
      menu_(board_.display(), board_.button(ButtonId::Page), board_.button(ButtonId::Plus),
            board_.button(ButtonId::Minus), board_.button(ButtonId::Run), params_),
      telemetry_(board_.uart(), params_, this) {}

void Car::init() {
    if (initialized_) return;

    board_.init();
    telemetry_.init();

    const uint32_t now = board_.clock().millis();
    fusion_.reset(now);
    drive_.reset(now);
    menu_.init();

    lastTelemetryMs_ = now;
    lastDistanceMm_  = IUltrasonic::kNoEcho;
    initialized_     = true;
}

void Car::proc() {
    if (!initialized_) return;

    const uint32_t now = board_.clock().millis();

    // Commands from UART are latched in the RX interrupt and applied here.
    if (pendingReset_) {
        pendingReset_ = false;
        reset();
    }
    if (pendingStop_) {
        pendingStop_ = false;
        stop();
    }

    // Menu (OLED + 4 buttons) is active only before the race starts.
    if (menu_.isEnabled()) menu_.proc(now);
    if (menu_.consumeRunRequest() || pendingStart_) {
        pendingStart_ = false;
        start(now);
    }

    pollCameras(now);
    const FusionOutput fusionOut = fusion_.takeOutput();

    if (running_) {
        readDistance();
        const DriveController::Output out = drive_.update(fusionOut, lastDistanceMm_, now);
        board_.servo().setPosition(out.steering);
        board_.motor().setPower(out.throttle);
    } else {
        board_.motor().setPower(0.0f);
    }

    sendTelemetry(now);
}

void Car::start(uint32_t nowMs) {
    running_         = true;
    raceStartMs_     = nowMs;
    lastTelemetryMs_ = nowMs;
    fusion_.reset(nowMs); // restarts the pattern-detection blackout timer
    drive_.reset(nowMs);
    menu_.disable();
    board_.servo().center();
    board_.motor().setEnabled(true);
    board_.motor().setPower(0.0f);
    board_.statusLed().write(true);
}

void Car::stop() {
    running_ = false;
    board_.motor().setPower(0.0f);
    board_.motor().setEnabled(false);
    board_.servo().center();
    board_.statusLed().write(false);
}

void Car::reset() {
    params_.resetToDefaults();
    if (running_) stop();
    const uint32_t now = board_.clock().millis();
    fusion_.reset(now);
    drive_.reset(now);
    lastDistanceMm_  = IUltrasonic::kNoEcho;
    lastTelemetryMs_ = now;
    pendingStart_    = false;
    pendingStop_     = false;
    menu_.enable();
}

void Car::onStartRequested() {
    pendingStart_ = true;
}

void Car::onStopRequested() {
    pendingStop_ = true;
}

void Car::onResetRequested() {
    pendingReset_ = true;
}

void Car::pollCameras(uint32_t nowMs) {
    for (std::size_t i = 0; i < kCameraCount; ++i) {
        const CameraSlot slot = i == 0 ? CameraSlot::A : CameraSlot::B;
        ILineCamera& cam      = board_.camera(slot);
        LineFrame frame{};
        if (cam.isFrameReady() && cam.readFrame(frame)) {
            fusion_.submit(slot, frame, nowMs);
        }
    }
}

void Car::readDistance() {
    IUltrasonic& sensor = board_.ultrasonic();
    if (sensor.isReady()) {
        lastDistanceMm_ = sensor.getDistanceMm();
    }
}

void Car::sendTelemetry(uint32_t nowMs) {
    if (!params_.telemetryEnabled) return;
    if (nowMs - lastTelemetryMs_ < params_.telemetryPeriodMs) return;
    lastTelemetryMs_ = nowMs;
    telemetry_.send(buildTelemetryFrame(nowMs));
}

TelemetryFrame Car::buildTelemetryFrame(uint32_t nowMs) const {
    TelemetryFrame frame{};
    frame.timestampMs = nowMs;
    if (running_) frame.flags |= kFlagRunning;
    if (drive_.stopper().isActive()) frame.flags |= kFlagPatternActive;
    if (drive_.stopper().isStopped()) frame.flags |= kFlagStopped;

    const LineTracker::Snapshot& a = fusion_.snapshot(CameraSlot::A);
    frame.positionA         = a.position;
    frame.filteredPositionA = a.filteredPosition;
    frame.correlationA      = fusion_.correlation(CameraSlot::A);
    frame.brightnessA       = a.brightness;
    frame.crossingsA        = a.crossings;
    frame.validA            = a.valid ? 1 : 0;

    const LineTracker::Snapshot& b = fusion_.snapshot(CameraSlot::B);
    frame.positionB         = b.position;
    frame.filteredPositionB = b.filteredPosition;
    frame.correlationB      = fusion_.correlation(CameraSlot::B);
    frame.brightnessB       = b.brightness;
    frame.crossingsB        = b.crossings;
    frame.validB            = b.valid ? 1 : 0;

    frame.throttle   = drive_.output().throttle;
    frame.steering   = drive_.output().steering;
    frame.distanceMm = lastDistanceMm_;
    frame.stopStage  = static_cast<uint8_t>(drive_.stopper().stage());
    return frame;
}

} // namespace kitty
