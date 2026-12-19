#include "mew/core/Clock.h"

Clock::Clock()
    : _last(clock::now())
    , _start(clock::now())
    , _delta(0.0)
    , _total(0.0)
    , _accumulator(0.0) {}

f64 Clock::deltaTime() const {
    return _delta;
}

f64 Clock::totalTime() const {
    return _total;
}

void Clock::tick() {
    auto now = clock::now();
    _delta = std::chrono::duration<f64>(now - _last).count();
    _total = std::chrono::duration<f64>(now - _start).count();
    _last = now;
    _accumulator += _delta;
}

bool Clock::shouldFixedUpdate(f64 fixedDelta) const {
    return _accumulator >= fixedDelta;
}

void Clock::consumeFixed(f64 fixedDelta) {
    _accumulator -= fixedDelta;
}

f64 Clock::timeUntilFixedUpdate(f64 fixedDelta) const {
    if (_accumulator >= fixedDelta) {
        return 0.0;
    }
    return fixedDelta - _accumulator;
}
