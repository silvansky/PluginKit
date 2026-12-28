#pragma once
#include <algorithm>
#include <cmath>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace sui
{
// Bare numbers use display units. A suffix, if present, must match the field.
inline std::optional<double> parseDisplayValue (std::string text, std::string_view unit)
{
    std::replace (text.begin(), text.end(), ',', '.');
    // libc++ can consume the x or d of an attached unit as part of a number.
    const auto first = text.find_first_not_of (" \t\r\n");
    if (first == std::string::npos) return {};
    const auto end = text.find_first_not_of ("0123456789.eE+-", first);
    std::istringstream input (text.substr (first, end - first));
    input.imbue (std::locale::classic());
    double value;
    if (! (input >> value) || ! input.eof() || ! std::isfinite (value)) return {};

    const auto start = text.find_first_not_of (" \t\r\n", end);
    if (start != std::string::npos)
    {
        auto suffix = text.substr (start, text.find_last_not_of (" \t\r\n") + 1 - start);
        const auto& facet = std::use_facet<std::ctype<char>> (std::locale::classic());
        facet.tolower (suffix.data(), suffix.data() + suffix.size());
        if (unit == "s" && suffix == "ms") return value / 1000.0;
        if (suffix != unit && ! (unit == "dB" && suffix == "db")) return {};
    }
    return unit == "%" ? value / 100.0 : value;
}
}
