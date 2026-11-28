#include "detail.hpp"
namespace qq::cognition::detail {
std::vector<JobSpec> followups(const Json& value,const DecisionContext& c,const Budget& remaining,const Config& config,bool specialist) {
  std::vector<JobSpec> result;
  if(c.job.spec.kind=="curiosity"||(c.scene.policy.proactive_paused&&!addressed(c,config))||remaining.max_children==0||remaining.max_depth==0||remaining.max_model_calls==0) return result;
  Json proposals=value.at("followups");
  if(!specialist&&value.at("action")=="investigate"&&value.contains("gap")) proposals.push_back({{"kind","curiosity"},{"question",value.at("gap").at("question")},{"gap",value.at("gap")}});
  if(!specialist&&value.at("uncertain").get<bool>()&&c.job.spec.kind=="foreground"&&proposals.empty()) proposals.push_back({{"kind","deep"},{"question",c.job.spec.question}});
  const auto cap=std::min({remaining.max_children,config.max_followups,static_cast<std::uint32_t>(proposals.size()),remaining.max_model_calls});
  std::set<std::string> seen;
  for(const auto& proposal:proposals) {
    if(result.size()>=cap) break;
    const auto kind=proposal.at("kind").get<std::string>(); const auto question=proposal.at("question").get<std::string>();
    if(kind==c.job.spec.kind||!seen.insert(kind+":"+question).second) continue;
    if(kind=="curiosity"&&c.scene.policy.proactive_paused) continue;
    if(kind=="deep"&&c.job.spec.kind!="foreground") continue;
    // Children receive an actual allocation of the remaining parent allowance, not a fresh policy default.
    const auto divisor=std::max<std::uint32_t>(1,cap);
    Budget budget=remaining;
    budget.max_model_calls=std::min<std::uint32_t>(2,remaining.max_model_calls/divisor);
    budget.max_input_tokens=remaining.max_input_tokens/divisor; budget.max_output_tokens=remaining.max_output_tokens/divisor;
    budget.max_tool_attempts=remaining.max_tool_attempts/divisor; budget.max_children=0; budget.max_depth=remaining.max_depth-1;
    if(budget.max_model_calls==0||budget.max_input_tokens==0||budget.max_output_tokens==0||budget.max_wall_ms==0) continue;
    JobSpec job{kind,c.scene.scope,c.scene.epoch,c.identity.revision,c.scene.policy.revision,budget,c.job.spec.deadline_at,question,{},c.job.spec.artifact_refs,c.job.job_id,{}};
    if(kind=="curiosity") {
      if(!proposal.contains("gap")||budget.max_tool_attempts==0) continue;
      job.curiosity_gap=proposal.at("gap").get<CuriosityGap>();
      job.curiosity_gap->max_observations=std::min(job.curiosity_gap->max_observations,budget.max_tool_attempts);
    }
    result.push_back(std::move(job));
  }
  return result;
}
}
