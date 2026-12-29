#include "csv_tick_reader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <ctime>
#include <vector>

// -----------------------------
// trim
// -----------------------------
static std::string trim(const std::string& s)
{
    size_t b = s.find_first_not_of(" \t\r\n");
    size_t e = s.find_last_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, e - b + 1);
}

// -----------------------------
// split
// -----------------------------
static std::vector<std::string> split(const std::string& line, char delim)
{
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, delim))
        out.push_back(trim(item));
    return out;
}

// -----------------------------
// ISO8601 → epoch ms
// -----------------------------
static bool parse_iso8601_ms(const std::string& s, int64_t& out_ms)
{
    std::string str = s;

    // Remove UTF-8 BOM
    if (str.size() >= 3 &&
        (unsigned char)str[0] == 0xEF &&
        (unsigned char)str[1] == 0xBB &&
        (unsigned char)str[2] == 0xBF)
    {
        str = str.substr(3);
    }

    // Strip quotes
    if (!str.empty() && str.front() == '"')
        str.erase(0, 1);
    if (!str.empty() && str.back() == '"')
        str.pop_back();

    // Remove trailing Z
    if (!str.empty() && str.back() == 'Z')
        str.pop_back();

    // Replace ISO 'T' with space
    for (char& c : str) {
        if (c == 'T') {
            c = ' ';
            break;
        }
    }

    // Split milliseconds
    int millis = 0;
    auto dot = str.find('.');
    if (dot != std::string::npos) {
        millis = std::stoi(str.substr(dot + 1, 3));
        str = str.substr(0, dot);
    }

    std::tm tm{};
    std::istringstream ss(str);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");

    // HARD validation
    if (ss.fail() ||
        tm.tm_hour < 0 || tm.tm_hour > 23 ||
        tm.tm_min < 0 || tm.tm_min  > 59 ||
        tm.tm_sec < 0 || tm.tm_sec  > 60)
    {
        return false;
    }

    time_t sec = _mkgmtime(&tm);
    if (sec == -1)
        return false;

    out_ms = static_cast<int64_t>(sec) * 1000 + millis;
    return true;
}



bool read_tick_csv(
    const std::string& path,
    TickCallback on_tick
) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "ERROR: Failed to open CSV\n";
        return false;
    }

    std::string header;
    std::getline(file, header);
    char delim = (header.find('\t') != std::string::npos) ? '\t' : ',';

    std::string line;
    int line_num = 1;

    while (std::getline(file, line)) {
        line_num++;

        auto cols = split(line, delim);
        if (cols.size() < 5) {
            std::cerr << "ERROR: Bad CSV at line " << line_num << "\n";
            return false;
        }

        Tick tick{};
        if (!parse_iso8601_ms(cols[2], tick.timestamp)) {
            std::cerr << "ERROR: Bad timestamp at line " << line_num << "\n";
            return false;
        }

        tick.bid = std::stod(cols[3]);
        tick.ask = std::stod(cols[4]);

        on_tick(tick);
    }

    return true;
}
