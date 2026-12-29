#pragma once
#include <cstdint>

static constexpr uint32_t BIN_MAGIC = 0x434E444C; // "CNDL"
static constexpr uint32_t BIN_VERSION = 1;

#pragma pack(push, 1)
struct BinHeader {
    uint32_t magic;
    uint32_t version;
    uint64_t candle_count;
};
#pragma pack(pop)
