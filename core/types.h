#pragma once
#include <cstddef>
#include <cstdint>

struct Tick {
    int64_t timestamp;   // unix ms
    double bid;
    double ask;
};

struct Candle {
    int64_t timestamp;   // start time of the candle (bucket)

    double open;
    double high;
    double low;
    double close;

    double volume;       // optional now, mandatory later
};

struct ChartView {
    int width;
    int height;

    size_t first_index;
    size_t last_index;

    double min_price;
    double max_price;
};
