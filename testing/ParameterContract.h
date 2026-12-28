#pragma once
#include <array>
#include <cmath>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

namespace kit {
// Only the three plain values sampled from the host's normalised range are
// approximate. Keep metadata, defaults and choice mappings byte-exact.
inline bool matchesParameter(std::string_view row, std::string_view metadata,
                             const std::array<float, 3>& probes, bool continuous,
                             std::string_view choices)
{
    if (!row.starts_with(metadata) || !row.ends_with(choices)
        || row.size() <= metadata.size() + choices.size())
        return false;
    row.remove_prefix(metadata.size());
    row.remove_suffix(choices.size());

    std::istringstream values {std::string(row)};
    values.imbue(std::locale::classic());
    values >> std::noskipws;
    for (float probe : probes)
    {
        double expected;
        if (values.get() != ' ' || !(values >> expected) || !std::isfinite(expected) || !std::isfinite(probe))
            return false;
        // The snapshot rounds to 3 decimals. Continuous mappings may also
        // differ by a few float operations across libm and FMA implementations.
        const double noise = continuous ? 4.0 * std::numeric_limits<float>::epsilon() * std::abs(probe) : 0.0;
        if (std::abs(expected - probe) > 0.0005 + noise) return false;
    }
    return values.eof();
}
}
