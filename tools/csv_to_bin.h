#pragma once
#include <string>
#include "../core/timeframe.h"

bool convert_csv_to_bin(
    const std::string& csv_path,
    const std::string& bin_path,
    Timeframe tf
);
