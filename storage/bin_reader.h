#pragma once
#include <string>
#include <vector>
#include "../core/types.h"

bool read_bin(
    const std::string& path,
    std::vector<Candle>& out
);
