#pragma once
#include <string>
#include <functional>
#include "../core/types.h"

using TickCallback = std::function<void(const Tick&)>;

bool read_tick_csv(
    const std::string& path,
    TickCallback on_tick
);
