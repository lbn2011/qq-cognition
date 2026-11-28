#include "detail.hpp"
namespace qq::cognition::detail {
AffectState decay_affect(const AffectState& before,Instant now) {
  auto result=before;
  const auto elapsed=std::max<std::int64_t>(0,(now-before.updated_at).count());
  const auto half=std::max<std::uint32_t>(1,before.half_life_ms);
  const double factor=std::exp2(-static_cast<double>(elapsed)/half);
  result.valence=std::clamp(before.valence*factor,-1.0,1.0);
  result.arousal=std::clamp(before.arousal*factor,0.0,1.0);
  result.confidence=std::clamp(before.confidence*factor,0.0,1.0);
  result.updated_at=now;
  return result;
}
}
