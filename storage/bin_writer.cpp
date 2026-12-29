#include "bin_writer.h"
#include "bin_format.h"
#include <fstream>

bool write_bin(
    const std::string& path,
    const std::vector<Candle>& candles,
    bool append
)
{
    if (candles.empty()) return true;

    std::ios::openmode mode = std::ios::binary;
    mode |= append ? std::ios::app : std::ios::trunc;

    std::ofstream out(path, mode);
    if (!out) return false;

    if (!append) {
        BinHeader header;
        header.magic = BIN_MAGIC;
        header.version = BIN_VERSION;
        header.candle_count = candles.size();

        out.write(reinterpret_cast<const char*>(&header), sizeof(header));
    }

    out.write(
        reinterpret_cast<const char*>(candles.data()),
        candles.size() * sizeof(Candle)
    );

    return true;
}
