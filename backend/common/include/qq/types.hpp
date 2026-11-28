#pragma once
#include "qq/result.hpp"
#include <boost/asio/awaitable.hpp>
#include <nlohmann/json.hpp>
#include <chrono>
#include <functional>
#include <vector>
namespace qq {
using Id = std::string;
using Instant = std::chrono::sys_time<std::chrono::milliseconds>;
using Tick = std::chrono::steady_clock::time_point;
using Json = nlohmann::json;
template<class T> using Task = boost::asio::awaitable<T>;
enum class AttentionTier { resident, active, archive };
NLOHMANN_JSON_SERIALIZE_ENUM(AttentionTier, {{AttentionTier::resident, "resident"}, {AttentionTier::active, "active"}, {AttentionTier::archive, "archive"}})
enum class MemoryKind { raw_event, episode, attributed_fact, relationship_belief, procedure, commitment, reflection, unresolved_question };
NLOHMANN_JSON_SERIALIZE_ENUM(MemoryKind, {{MemoryKind::raw_event, "raw_event"}, {MemoryKind::episode, "episode"}, {MemoryKind::attributed_fact, "attributed_fact"}, {MemoryKind::relationship_belief, "relationship_belief"}, {MemoryKind::procedure, "procedure"}, {MemoryKind::commitment, "commitment"}, {MemoryKind::reflection, "reflection"}, {MemoryKind::unresolved_question, "unresolved_question"}})
enum class MemoryStatus { candidate, supported, disputed, superseded, expired, deleted };
NLOHMANN_JSON_SERIALIZE_ENUM(MemoryStatus, {{MemoryStatus::candidate, "candidate"}, {MemoryStatus::supported, "supported"}, {MemoryStatus::disputed, "disputed"}, {MemoryStatus::superseded, "superseded"}, {MemoryStatus::expired, "expired"}, {MemoryStatus::deleted, "deleted"}})
enum class MemoryUse { recall, generation, relationship, consolidation, evaluation };
NLOHMANN_JSON_SERIALIZE_ENUM(MemoryUse, {{MemoryUse::recall, "recall"}, {MemoryUse::generation, "generation"}, {MemoryUse::relationship, "relationship"}, {MemoryUse::consolidation, "consolidation"}, {MemoryUse::evaluation, "evaluation"}})
}
