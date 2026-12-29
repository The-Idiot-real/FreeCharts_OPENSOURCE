#include "bin_reader.h"
#include "bin_format.h"
#include <fstream>

bool read_bin(
    const std::string& path,
    std::vector<Candle>& out
) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    BinHeader header;
    in.read(reinterpret_cast<char*>(&header), sizeof(header));

    if (!in) return false;
    if (header.magic != BIN_MAGIC) return false;
    if (header.version != BIN_VERSION) return false;

    out.resize(header.candle_count);
    in.read(
        reinterpret_cast<char*>(out.data()),
        header.candle_count * sizeof(Candle)
    );

    return true;
}
