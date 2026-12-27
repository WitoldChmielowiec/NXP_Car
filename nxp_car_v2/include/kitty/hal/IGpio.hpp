#pragma once

namespace kitty {

/// Single digital GPIO line. Direction/pull-up are fixed at construction on RT1062.
class IGpio {
public:
    virtual ~IGpio() = default;

    virtual void init() = 0;
    virtual void write(bool high) = 0;
    virtual bool read() = 0;
    virtual void toggle() = 0;
};

} // namespace kitty
