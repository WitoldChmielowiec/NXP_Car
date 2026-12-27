#pragma once

#include "kitty/hal/IBoard.hpp"
#include "kitty/hal/II2c.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace kitty::sim {

/// Software millisecond clock (host test double for rt1062::SystemClock).
class SimClock final : public IClock {
public:
    uint32_t millis() override { return ms_; }
    uint32_t micros() override { return ms_ * 1000u; }
    void     delayMs(uint32_t ms) override { ms_ += ms; }
    void     advanceMs(uint32_t ms) { ms_ += ms; }
    void     setMs(uint32_t ms) { ms_ = ms; }

private:
    uint32_t ms_ = 0;
};

/// Captures transmitted bytes and lets tests inject RX bytes.
class SimUart final : public IUart {
public:
    void init() override {}
    void write(uint8_t byte) override { tx_.push_back(byte); }
    void write(const uint8_t* data, std::size_t length) override {
        if (data != nullptr) tx_.insert(tx_.end(), data, data + length);
    }
    void setRxCallback(RxCallback callback, void* context) override {
        callback_ = callback;
        context_  = context;
    }

    void injectRx(uint8_t byte) {
        if (callback_ != nullptr) callback_(context_, byte);
    }
    const std::vector<uint8_t>& tx() const { return tx_; }
    void clearTx() { tx_.clear(); }

private:
    std::vector<uint8_t> tx_;
    RxCallback callback_ = nullptr;
    void*      context_  = nullptr;
};

/// Simulated GPIO line. Buttons are active low.
class SimGpio final : public IGpio {
public:
    explicit SimGpio(bool inputHigh = true) : inputLevel_(inputHigh) {}

    void init() override {}
    void write(bool high) override { outputLevel_ = high; }
    bool read() override { return inputLevel_; }
    void toggle() override { outputLevel_ = !outputLevel_; }

    void simulateInput(bool high) { inputLevel_ = high; }
    void setPressed(bool pressed) { inputLevel_ = !pressed; }
    bool outputLevel() const { return outputLevel_; }

private:
    bool inputLevel_  = true;
    bool outputLevel_ = false;
};

/// Records every I2C write (for OLED driver verification).
class SimI2c final : public II2c {
public:
    struct Transaction {
        uint8_t              address;
        std::vector<uint8_t> data;
    };

    void init() override { ++initCount; }
    bool write(uint8_t address, const uint8_t* data, std::size_t length) override {
        transactions.push_back(Transaction{address, std::vector<uint8_t>(data, data + length)});
        return true;
    }

    int                      initCount = 0;
    std::vector<Transaction> transactions;
};

/// Line camera test double; frames are pushed by the scenario/test.
class SimCamera final : public ILineCamera {
public:
    void init() override {
        frame_.fill(0);
        ready_ = false;
    }
    void start() override { enabled_ = true; }
    void stop() override {
        enabled_ = false;
        ready_   = false;
    }
    bool isFrameReady() const override { return ready_; }
    bool readFrame(LineFrame& out) override {
        if (!ready_) return false;
        out    = frame_;
        ready_ = false;
        return true;
    }
    const LineFrame& frame() const override { return frame_; }

    void injectFrame(const LineFrame& frame) {
        frame_ = frame;
        ready_ = true;
    }

private:
    LineFrame frame_{};
    bool      enabled_ = false;
    bool      ready_   = false;
};

/// Drive motor test double recording the applied command.
class SimMotor final : public IMotor {
public:
    void init() override {
        power_   = 0.0f;
        enabled_ = false;
        braking_ = false;
    }
    void setPower(float power) override {
        power_   = power;
        braking_ = false;
    }
    void brake() override {
        power_   = 0.0f;
        braking_ = true;
    }
    void setEnabled(bool enabled) override { enabled_ = enabled; }
    float power() const override { return power_; }
    bool  enabled() const override { return enabled_; }
    bool  braking() const { return braking_; }

private:
    float power_   = 0.0f;
    bool  enabled_ = false;
    bool  braking_ = false;
};

/// Steering servo test double.
class SimServo final : public IServo {
public:
    void init() override { position_ = 0.0f; }
    void setPosition(float normalized) override { position_ = normalized; }
    void center() override { position_ = 0.0f; }
    void disable() override {}
    float position() const override { return position_; }

private:
    float position_ = 0.0f;
};

/// Ultrasonic test double.
class SimUltrasonic final : public IUltrasonic {
public:
    void init() override {
        distanceMm_ = kNoEcho;
        ready_      = false;
    }
    bool isReady() const override { return ready_; }
    uint16_t getDistanceMm() override {
        ready_ = false;
        return distanceMm_;
    }

    void injectDistance(uint16_t distanceMm) {
        distanceMm_ = distanceMm;
        ready_      = true;
    }

private:
    uint16_t distanceMm_ = kNoEcho;
    bool     ready_      = false;
};

/// Complete simulated car board for host tests and the simulator demo.
class SimBoard final : public IBoard {
public:
    SimBoard();

    void init() override;

    IClock&      clock() override { return clock_; }
    IUart&       uart() override { return uart_; }
    IDisplay&    display() override { return display_; }
    ILineCamera& camera(CameraSlot slot) override;
    IMotor&      motor() override { return motor_; }
    IServo&      servo() override { return servo_; }
    IUltrasonic& ultrasonic() override { return ultrasonic_; }
    IGpio&       button(ButtonId id) override;
    IGpio&       statusLed() override { return statusLed_; }

    // ---- Simulation helpers ----
    void injectFrame(CameraSlot slot, const LineFrame& frame);
    void pressButton(ButtonId id);
    void releaseButton(ButtonId id);
    void injectDistance(uint16_t distanceMm);
    void injectUart(uint8_t byte);
    void advanceMs(uint32_t ms);

    // ---- Concrete accessors for assertions ----
    SimClock&       simClock() { return clock_; }
    SimUart&        simUart() { return uart_; }
    SimI2c&         simI2c() { return i2c_; }
    SimCamera&      simCamera(CameraSlot slot);
    SimMotor&       simMotor() { return motor_; }
    SimServo&       simServo() { return servo_; }
    SimUltrasonic&  simUltrasonic() { return ultrasonic_; }
    SimGpio&        buttonGpio(ButtonId id);
    SimGpio&        led() { return statusLed_; }
    rt1062::OledI2c& oled() { return display_; }

private:
    SimClock        clock_;
    SimUart         uart_;
    SimI2c          i2c_;
    rt1062::OledI2c display_;

    SimCamera       camA_;
    SimCamera       camB_;
    SimMotor        motor_;
    SimServo        servo_;
    SimUltrasonic   ultrasonic_;

    SimGpio         buttonPage_;
    SimGpio         buttonPlus_;
    SimGpio         buttonMinus_;
    SimGpio         buttonRun_;
    SimGpio         statusLed_{false};
};

} // namespace kitty::sim
