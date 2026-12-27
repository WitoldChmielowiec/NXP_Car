#pragma once

#include "kitty/Params.hpp"
#include "kitty/hal/IDisplay.hpp"
#include "kitty/hal/IGpio.hpp"

#include <cstdint>

namespace kitty {

/// On-board OLED menu operating on Params (replaces the old 7-segment menu).
///
/// 4 buttons: PAGE (next item), + (increase), - (decrease), RUN (start race).
/// While the menu is enabled it renders the current item and handles button
/// presses; pressing RUN raises the run request and disables the menu.
class Menu {
public:
    Menu(IDisplay& display, IGpio& btnPage, IGpio& btnPlus, IGpio& btnMinus, IGpio& btnRun, Params& params);

    void init();
    /// Polls buttons and redraws when something changed. Call every main-loop iteration.
    void proc(uint32_t nowMs);

    /// True once after RUN was pressed; clears the request.
    bool consumeRunRequest();
    void disable();
    void enable();
    bool isEnabled() const { return enabled_; }

private:
    enum class ItemType : uint8_t { Float, Int, Bool };

    struct Item {
        const char* label;
        ItemType    type;
        float    Params::* floatMember;
        uint32_t Params::* uintMember;
        uint16_t Params::* u16Member;
        uint8_t  Params::* u8Member;
        bool     Params::* boolMember;
        float step;
        float min;
        float max;
    };

    struct ButtonState {
        bool     lastPressed = false;
        uint32_t lastPressMs = 0;
    };

    static const Item* items();
    static uint8_t     itemCount();

    float getValue(const Item& item) const;
    void  setValue(const Item& item, float value);
    void  adjust(const Item& item, float delta);
    void  render();
    bool  pressedEdge(IGpio& button, ButtonState& state, uint32_t nowMs);

    IDisplay& display_;
    IGpio&    btnPage_;
    IGpio&    btnPlus_;
    IGpio&    btnMinus_;
    IGpio&    btnRun_;
    Params&   params_;

    uint8_t     currentItem_  = 0;
    bool        enabled_      = false;
    bool        runRequested_ = false;
    ButtonState pageState_{};
    ButtonState plusState_{};
    ButtonState minusState_{};
    ButtonState runState_{};
};

} // namespace kitty
