#include "csv_to_bin.h"
#include "../csv/csv_tick_reader.h"
#include "../core/tick_aggregator.h"
#include "../storage/bin_writer.h"
#include <vector>
#include <iostream>

bool convert_csv_to_bin(
    const std::string& csv_path,
    const std::string& bin_path,
    Timeframe tf
)
{
    TickAggregator agg(tf);
    std::vector<Candle> candles;

    bool ok = read_tick_csv(csv_path, [&](const Tick& t) {
        Candle c;
        if (agg.process_tick(t, c))
            candles.push_back(c);
        });

    Candle last;
    if (agg.flush(last))
        candles.push_back(last);

    if (!ok || candles.empty()) return false;

    return write_bin(bin_path, candles);
}
