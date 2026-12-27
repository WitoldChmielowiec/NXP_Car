#include "kitty/app/Menu.hpp"

#include <algorithm>
#include <cstdio>

namespace kitty {

namespace {
constexpr uint32_t kDebounceMs       = 150;
constexpr uint8_t  kMenuItemCount    = 21;
} // namespace

Menu::Menu(IDisplay& display, IGpio& btnPage, IGpio& btnPlus, IGpio& btnMinus, IGpio& btnRun,
           Params& params)
    : display_(display),
      btnPage_(btnPage),
      btnPlus_(btnPlus),
      btnMinus_(btnMinus),
      btnRun_(btnRun),
      params_(params) {}

const Menu::Item* Menu::items() {
    // Columns: label, type, float, uint32, uint16, uint8, bool, step, min, max.
    static const Item kItems[kMenuItemCount] = {
        {"Target throttle", ItemType::Float, &Params::targetThrottle, nullptr, nullptr, nullptr, nullptr,
         0.05f, 0.0f, 1.0f},
        {"Creep throttle", ItemType::Float, &Params::creepThrottle, nullptr, nullptr, nullptr, nullptr,
         0.05f, 0.0f, 1.0f},
        {"Corner speed gain", ItemType::Float, &Params::cornerSpeedGain, nullptr, nullptr, nullptr,
         nullptr, 0.002f, 0.0f, 0.1f},
        {"Min corner factor", ItemType::Float, &Params::minCornerFactor, nullptr, nullptr, nullptr,
         nullptr, 0.05f, 0.1f, 1.0f},
        {"Throttle ramp", ItemType::Float, &Params::throttleRampPerSec, nullptr, nullptr, nullptr,
         nullptr, 0.1f, 0.1f, 10.0f},
        {"Servo divider", ItemType::Float, &Params::servoDivider, nullptr, nullptr, nullptr, nullptr,
         0.5f, 1.0f, 100.0f},
        {"Steering trim", ItemType::Float, &Params::steeringTrim, nullptr, nullptr, nullptr, nullptr,
         0.05f, -1.0f, 1.0f},
        {"Steering gain", ItemType::Float, &Params::steeringGain, nullptr, nullptr, nullptr, nullptr,
         0.05f, 0.0f, 3.0f},
        {"Line filter alpha", ItemType::Float, &Params::lineFilterAlpha, nullptr, nullptr, nullptr,
         nullptr, 0.05f, 0.01f, 1.0f},
        {"Brightness mean a", ItemType::Float, &Params::brightnessMeanAlpha, nullptr, nullptr, nullptr,
         nullptr, 0.05f, 0.01f, 1.0f},
        {"Frame filter alpha", ItemType::Float, &Params::frameFilterAlpha, nullptr, nullptr, nullptr,
         nullptr, 0.05f, 0.01f, 1.0f},
        {"Crossing mult", ItemType::Float, &Params::crossingsBrightnessMultiplier, nullptr, nullptr,
         nullptr, nullptr, 0.05f, 0.1f, 5.0f},
        {"Crossings cut", ItemType::Int, nullptr, nullptr, nullptr, &Params::crossingsCut, nullptr,
         1.0f, 0.0f, 20.0f},
        {"Pattern corr thresh", ItemType::Float, &Params::patternCorrelationThreshold, nullptr, nullptr,
         nullptr, nullptr, 0.01f, 0.0f, 1.0f},
        {"Pattern timeout ms", ItemType::Int, nullptr, &Params::patternDetectTimeoutMs, nullptr, nullptr,
         nullptr, 100.0f, 0.0f, 10000.0f},
        {"Pattern min crosses", ItemType::Int, nullptr, nullptr, nullptr, &Params::patternMinCrossings,
         nullptr, 1.0f, 0.0f, 20.0f},
        {"Pattern stop", ItemType::Bool, nullptr, nullptr, nullptr, nullptr, &Params::patternStopEnabled,
         1.0f, 0.0f, 1.0f},
        {"Slowdown ms", ItemType::Int, nullptr, &Params::slowdownMs, nullptr, nullptr, nullptr,
         100.0f, 0.0f, 10000.0f},
        {"Creep timeout ms", ItemType::Int, nullptr, &Params::creepTimeoutMs, nullptr, nullptr, nullptr,
         100.0f, 0.0f, 10000.0f},
        {"Stop distance mm", ItemType::Int, nullptr, nullptr, &Params::stopDistanceMm, nullptr, nullptr,
         10.0f, 10.0f, 2000.0f},
        {"Telemetry period ms", ItemType::Int, nullptr, &Params::telemetryPeriodMs, nullptr, nullptr,
         nullptr, 5.0f, 1.0f, 1000.0f},
    };
    return kItems;
}

uint8_t Menu::itemCount() {
    return kMenuItemCount;
}

void Menu::init() {
    currentItem_  = 0;
    runRequested_ = false;
    pageState_    = {};
    plusState_    = {};
    minusState_   = {};
    runState_     = {};
    enabled_      = true;
    render();
}

void Menu::enable() {
    enabled_ = true;
    render();
}

void Menu::disable() {
    enabled_ = false;
    display_.clear();
    display_.show();
}

bool Menu::consumeRunRequest() {
    const bool requested = runRequested_;
    runRequested_        = false;
    return requested;
}

float Menu::getValue(const Item& item) const {
    switch (item.type) {
        case ItemType::Float:
            return item.floatMember != nullptr ? params_.*item.floatMember : 0.0f;
        case ItemType::Int:
            if (item.uintMember != nullptr) return static_cast<float>(params_.*item.uintMember);
            if (item.u16Member != nullptr) return static_cast<float>(params_.*item.u16Member);
            if (item.u8Member != nullptr) return static_cast<float>(params_.*item.u8Member);
            return 0.0f;
        case ItemType::Bool:
            return (item.boolMember != nullptr && params_.*item.boolMember) ? 1.0f : 0.0f;
    }
    return 0.0f;
}

void Menu::setValue(const Item& item, float value) {
    const float clamped = std::clamp(value, item.min, item.max);
    switch (item.type) {
        case ItemType::Float:
            if (item.floatMember != nullptr) params_.*item.floatMember = clamped;
            break;
        case ItemType::Int:
            if (item.uintMember != nullptr) {
                params_.*item.uintMember = static_cast<uint32_t>(clamped);
            } else if (item.u16Member != nullptr) {
                params_.*item.u16Member = static_cast<uint16_t>(clamped);
            } else if (item.u8Member != nullptr) {
                params_.*item.u8Member = static_cast<uint8_t>(clamped);
            }
            break;
        case ItemType::Bool:
            if (item.boolMember != nullptr) params_.*item.boolMember = clamped > 0.5f;
            break;
    }
}

void Menu::adjust(const Item& item, float delta) {
    if (item.type == ItemType::Bool) {
        setValue(item, getValue(item) > 0.5f ? 0.0f : 1.0f);
        return;
    }
    setValue(item, getValue(item) + delta * item.step);
}

void Menu::render() {
    const Item* list  = items();
    const uint8_t count = itemCount();
    if (currentItem_ >= count) currentItem_ = 0;
    const Item& item = list[currentItem_];

    char line[IDisplay::kColumns + 1];

    display_.clear();

    std::snprintf(line, sizeof(line), "%u/%u", static_cast<unsigned>(currentItem_ + 1),
                  static_cast<unsigned>(count));
    display_.setCursor(0, 0);
    display_.print(line);

    display_.setCursor(0, 2);
    display_.print(item.label);

    display_.setCursor(0, 4);
    switch (item.type) {
        case ItemType::Bool:
            display_.print(getValue(item) > 0.5f ? "[ ON ]" : "[ OFF ]");
            break;
        case ItemType::Int:
            std::snprintf(line, sizeof(line), "%ld", static_cast<long>(getValue(item)));
            display_.print(line);
            break;
        case ItemType::Float:
            std::snprintf(line, sizeof(line), "%.3f", static_cast<double>(getValue(item)));
            display_.print(line);
            break;
    }

    display_.setCursor(0, 7);
    display_.print("PAGE  +  -  RUN");
    display_.show();
}

bool Menu::pressedEdge(IGpio& button, ButtonState& state, uint32_t nowMs) {
    const bool pressed = !button.read(); // buttons are active low
    bool event = false;
    if (pressed && !state.lastPressed &&
        (state.lastPressMs == 0 || nowMs - state.lastPressMs >= kDebounceMs)) {
        event            = true;
        state.lastPressMs = nowMs;
    }
    state.lastPressed = pressed;
    return event;
}

void Menu::proc(uint32_t nowMs) {
    if (!enabled_) return;

    const bool page  = pressedEdge(btnPage_, pageState_, nowMs);
    const bool plus  = pressedEdge(btnPlus_, plusState_, nowMs);
    const bool minus = pressedEdge(btnMinus_, minusState_, nowMs);
    const bool run   = pressedEdge(btnRun_, runState_, nowMs);

    if (!page && !plus && !minus && !run) return;

    if (run) {
        runRequested_ = true;
        disable();
        return;
    }

    if (page) {
        currentItem_ = static_cast<uint8_t>((currentItem_ + 1) % itemCount());
    }
    const Item& item = items()[currentItem_];
    if (plus) adjust(item, +1.0f);
    if (minus) adjust(item, -1.0f);

    render();
}

} // namespace kitty
