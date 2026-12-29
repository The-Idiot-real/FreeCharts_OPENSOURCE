#pragma once
#include <string>
#include <vector>
#include "../core/types.h"

bool write_bin(
    const std::string& path,
    const std::vector<Candle>& candles,
    bool append = false
);
