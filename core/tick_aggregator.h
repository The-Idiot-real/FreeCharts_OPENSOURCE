#pragma once
#include "types.h"
#include "timeframe.h"

class TickAggregator {
public:
    explicit TickAggregator(Timeframe tf);

    // ✅ ADD THIS
    TickAggregator(int64_t timeframe_ms);
    
    // returns true if a candle completed
    bool process_tick(const Tick& tick, Candle& out_candle);

    // flush last candle
    bool flush(Candle& out_candle);

private:
    int64_t bucket_ms_;
    int64_t current_bucket_;
    bool has_candle_;
    Candle current_;
};
