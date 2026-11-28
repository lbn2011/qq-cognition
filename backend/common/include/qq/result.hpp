#pragma once
#include <optional>
#include <string>
#include <variant>
#include <cstdint>
namespace qq {
using Revision = std::uint64_t;
struct Error { std::string code; std::string message; bool retryable; std::optional<Revision> current_revision; };
template<class T> using Result = std::variant<T, Error>;
using Status = Result<std::monostate>;
template<class T> struct CommitResult { T value; bool replayed; };
}
