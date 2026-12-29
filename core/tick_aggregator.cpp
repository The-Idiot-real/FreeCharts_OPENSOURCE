#include "tick_aggregator.h"
#include "timeframe.h"


// -----------------------------
// timeframe → milliseconds
// -----------------------------


TickAggregator::TickAggregator(Timeframe tf)
    : bucket_ms_(timeframe_to_ms(tf)),
    current_bucket_(0),
    has_candle_(false),
    current_{}
{
}

TickAggregator::TickAggregator(int64_t timeframe_ms)
    : bucket_ms_(timeframe_ms),
    current_bucket_(0),
    has_candle_(false),
    current_{}
{
}


bool TickAggregator::process_tick(const Tick& tick, Candle& out_candle)
{
    const double price = (tick.bid + tick.ask) * 0.5;
    const int64_t tick_bucket =
        (tick.timestamp / bucket_ms_) * bucket_ms_;

    if (!has_candle_) {
        current_bucket_ = tick_bucket;
        has_candle_ = true;

        current_.timestamp = tick_bucket;
        current_.open = price;
        current_.high = price;
        current_.low = price;
        current_.close = price;
        return false;
    }

    if (tick_bucket == current_bucket_) {
        if (price > current_.high) current_.high = price;
        if (price < current_.low)  current_.low = price;
        current_.close = price;
        return false;
    }

    // new candle
    out_candle = current_;

    current_bucket_ = tick_bucket;
    current_.timestamp = tick_bucket;
    current_.open = price;
    current_.high = price;
    current_.low = price;
    current_.close = price;

    return true;
}

bool TickAggregator::flush(Candle& out_candle)
{
    if (!has_candle_) return false;
    out_candle = current_;
    has_candle_ = false;
    return true;
}
