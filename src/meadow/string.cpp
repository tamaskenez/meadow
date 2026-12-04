#include "meadow/string.h"

#include <cctype>

std::string toupper(std::string_view s)
{
    std::string r(s);
    for (auto& c : r) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return r;
}
