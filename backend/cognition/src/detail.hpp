#pragma once
#include "qq/cognition/service.hpp"
#include <algorithm>
#include <cmath>
#include <set>
namespace qq::cognition::detail {
inline Error failure(std::string code,std::string message) { return {std::move(code),std::move(message),false,{}}; }
inline bool same_scope(const Scope& a,const Scope& b) { return a.account_id==b.account_id&&a.scene_id==b.scene_id; }
inline bool same_ref(const EvidenceRef& a,const EvidenceRef& b) { return a.kind==b.kind&&a.id==b.id&&a.revision==b.revision; }
inline void append_ref(std::vector<EvidenceRef>& refs,const EvidenceRef& ref) {
  if(std::none_of(refs.begin(),refs.end(),[&](const auto& old){return same_ref(old,ref);})) refs.push_back(ref);
}
std::optional<Error> invalid_context(const DecisionContext&,const Job&,IClock&,std::stop_token);
AffectState decay_affect(const AffectState&,Instant);
bool addressed(const DecisionContext&,const Config&);
bool cooling_down(const SceneState&,Instant);
CognitionResult quiet(const DecisionContext&,Instant,std::string);
struct Prepared {
  Json document;
  AuthContext auth;
  std::vector<EvidenceRef> permitted;
  std::vector<MemoryRecord> memories;
  AffectState affect;
};
Task<Result<Prepared>> prepare(IMemoryService&,IClock&,const DecisionContext&,const Config&,std::stop_token);
struct Completion { Json value; Prepared prepared; Budget remaining; };
Task<Result<Completion>> complete(IModelClient&,IMemoryService&,IClock&,const DecisionContext&,Prepared,const Config&,bool specialist,std::stop_token);
Json terminal_schema(bool specialist);
void strict_terminal(const Json&,bool specialist);
Result<std::vector<EvidenceRef>> checked_refs(const Json&,const Prepared&);
Result<std::vector<MemoryCandidate>> checked_proposals(const Json&,const Prepared&,const DecisionContext&,const Config&,Instant);
std::vector<JobSpec> followups(const Json&,const DecisionContext&,const Budget&,const Config&,bool specialist);
}
