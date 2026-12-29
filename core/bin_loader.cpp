#include "bin_loader.h"
#include <fstream>

bool load_bin(const char* path, std::vector<Candle>& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;

    Candle c;
    while (f.read((char*)&c, sizeof(Candle)))
        out.push_back(c);

    return !out.empty();
}
