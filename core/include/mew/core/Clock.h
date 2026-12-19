#pragma once

#include "mew/core/Types.h"

#include <chrono>

class Clock {
public:
    Clock();

    f64 deltaTime() const;
    f64 totalTime() const;

    void tick();
    bool shouldFixedUpdate(f64 fixedDelta) const;
    void consumeFixed(f64 fixedDelta);
    f64 timeUntilFixedUpdate(f64 fixedDelta) const;

private:
    using clock = std::chrono::high_resolution_clock;

    clock::time_point _last;
    clock::time_point _start;
    f64 _delta;
    f64 _total;
    f64 _accumulator;
};
