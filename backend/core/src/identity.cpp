#include "qq/core/identity.hpp"
namespace qq::core {
std::string tuple_sha256(std::span<const std::string>) { return {}; }
Id event_identity(const IngressEvent&) { return {}; }
std::string immutable_payload_hash(const IngressEvent&) { return {}; }
Status validate_ingress(const IngressEvent&) { return Error{"INVALID_EVENT", "Ingress not implemented", false, {}}; }
}
