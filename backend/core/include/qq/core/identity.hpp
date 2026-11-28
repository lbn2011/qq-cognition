#pragma once
#include "qq/ports.hpp"
#include <span>
namespace qq::core {
// Canonical tuple encoding: decimal UTF-8 byte length, colon, exact bytes per field.
std::string tuple_sha256(std::span<const std::string> fields);
Id event_identity(const IngressEvent&);
std::string immutable_payload_hash(const IngressEvent&);
Status validate_ingress(const IngressEvent&);
}
