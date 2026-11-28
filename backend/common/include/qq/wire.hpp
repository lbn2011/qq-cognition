#pragma once
#include "qq/result.hpp"
#include <string_view>
namespace qq {
Result<Revision> parse_revision(std::string_view value);
std::string format_revision(Revision value);
}
