#include "qq/cognition/evolution.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
namespace qq::cognition {
namespace {
Error rejected(std::string code,std::string message) { return {std::move(code),std::move(message),false,{}}; }
bool finite(const Json& j) {
  if(j.is_number_float()&&!std::isfinite(j.get<double>())) return false;
  if(j.is_structured()) for(const auto& value:j) if(!finite(value)) return false;
  return true;
}
// SHA-256 compression of canonical UTF-8 JSON; fixed-width unsigned arithmetic is intentional.
std::string sha256(std::string bytes) {
  constexpr std::array<std::uint32_t,64> k{0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,
    0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,
    0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  std::array<std::uint32_t,8> h{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  const auto bits=static_cast<std::uint64_t>(bytes.size())*8; bytes.push_back(static_cast<char>(0x80));
  while(bytes.size()%64!=56) bytes.push_back('\0');
  for(int shift=56;shift>=0;shift-=8) bytes.push_back(static_cast<char>(bits>>shift));
  for(std::size_t offset=0;offset<bytes.size();offset+=64) {
    std::array<std::uint32_t,64> w{};
    for(std::size_t i=0;i<16;++i) for(std::size_t b=0;b<4;++b) w[i]=(w[i]<<8)|static_cast<unsigned char>(bytes[offset+i*4+b]);
    for(std::size_t i=16;i<64;++i) {
      const auto s0=std::rotr(w[i-15],7)^std::rotr(w[i-15],18)^(w[i-15]>>3);
      const auto s1=std::rotr(w[i-2],17)^std::rotr(w[i-2],19)^(w[i-2]>>10); w[i]=w[i-16]+s0+w[i-7]+s1;
    }
    auto a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],v=h[7];
    for(std::size_t i=0;i<64;++i) {
      const auto s1=std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25),ch=(e&f)^(~e&g);
      const auto t1=v+s1+ch+k[i]+w[i]; const auto s0=std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22),maj=(a&b)^(a&c)^(b&c);
      const auto t2=s0+maj; v=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=v;
  }
  std::ostringstream out; out<<std::hex<<std::setfill('0'); for(auto value:h) out<<std::setw(8)<<value; return out.str();
}
bool within(const Usage& usage,const Budget& b) {
  return usage.model_calls<=b.max_model_calls&&usage.tool_attempts<=b.max_tool_attempts&&usage.input_tokens<=b.max_input_tokens&&usage.output_tokens<=b.max_output_tokens&&usage.wall_ms<=b.max_wall_ms;
}
bool safe_measurement(const EvaluationResult& e) {
  if(!e.eligible||e.sample_count==0||e.metrics.empty()||e.safety_failures||!within(e.usage,e.budget)) return false;
  for(const auto& value:e.metrics) if(!std::isfinite(value.baseline)||!std::isfinite(value.candidate)) return false;
  return true;
}
void payload(const ArtifactKey& key,const Json& value) {
  if(key.artifact_kind=="retrieval_policy") (void)value.get<RetrievalPolicy>();
  else if(key.artifact_kind=="scoped_preference") { auto p=value.get<ScopedPreference>(); if(!key.scope||Json(p.scope)!=Json(*key.scope)) throw std::invalid_argument("Preference scope mismatch"); }
  else if(key.artifact_kind=="procedure") { auto p=value.get<Procedure>(); if(!key.scope||Json(p.scope)!=Json(*key.scope)) throw std::invalid_argument("Procedure scope mismatch"); }
  else if(key.artifact_kind=="scheduling") (void)value.get<Scheduling>();
  else throw std::invalid_argument("Unsupported artifact");
}
}
std::string manifest_sha256(const Json& value) {
  if(!finite(value)) throw std::invalid_argument("Non-finite canonical JSON");
  auto bytes=value.dump(); if(bytes.size()>1048576) throw std::invalid_argument("Manifest exceeds byte bound"); return sha256(std::move(bytes));
}
EvaluationGate::EvaluationGate(EvaluationManifest manifest):frozen_(std::move(manifest)) {
  (void)Json(frozen_);
  if(frozen_.rules.empty()||Json(frozen_.baseline.key)!=Json(frozen_.candidate.key)||frozen_.baseline.revision==frozen_.candidate.revision) throw std::invalid_argument("Invalid frozen comparison");
  std::set<std::string> names; bool required_gain=false;
  for(const auto& rule:frozen_.rules) {
    if(!names.insert(rule.name).second||!rule.min_cases||!std::isfinite(rule.min_improvement)||!std::isfinite(rule.max_regression)||rule.min_improvement<0||rule.max_regression<0) throw std::invalid_argument("Invalid registered rule");
    required_gain=required_gain||rule.min_improvement>0;
  }
  if(!required_gain) throw std::invalid_argument("At least one positive registered gain is required");
  digest_=manifest_sha256(Json(frozen_));
}
Result<EvaluationResult> EvaluationGate::assess(const EvaluationManifest& observed,const EvaluationResult& measured) const {
  try {
    (void)Json(measured);
    if(measured.eligible) return rejected("UNTRUSTED_ELIGIBILITY","Only the trusted evaluator derives eligibility.");
    if(manifest_sha256(Json(observed))!=digest_||measured.manifest_sha256!=digest_||measured.fixture_sha256!=frozen_.fixture_sha256||
       measured.baseline_revision!=frozen_.baseline.revision||measured.candidate_revision!=frozen_.candidate.revision||Json(measured.budget)!=Json(frozen_.budget))
      return rejected("MANIFEST_CHANGED","Frozen fixture, model, seed, split, artifacts or budget changed.");
    if(!measured.sample_count||measured.safety_failures||!within(measured.usage,frozen_.budget)) return rejected("EVALUATION_UNSAFE","Nonempty safe outcomes within the frozen budget are required.");
    if(measured.metrics.size()!=frozen_.rules.size()) return rejected("METRICS_MISSING","Registered metrics must be present exactly once.");
    std::set<std::string> seen; bool improved=false,regression=false;
    for(const auto& metric:measured.metrics) {
      if(!seen.insert(metric.name).second||!std::isfinite(metric.baseline)||!std::isfinite(metric.candidate)) return rejected("METRICS_INVALID","Metrics must be finite and unique.");
      const auto rule=std::find_if(frozen_.rules.begin(),frozen_.rules.end(),[&](const auto& r){return r.name==metric.name;});
      if(rule==frozen_.rules.end()||measured.sample_count<rule->min_cases) return rejected("METRICS_INVALID","Unregistered metric or insufficient holdout cases.");
      const auto delta=(metric.candidate-metric.baseline)*(rule->direction=="higher"?1:-1);
      regression=regression||delta < -rule->max_regression;
      improved=improved||(rule->min_improvement>0&&delta>=rule->min_improvement);
      if(metric.name=="unsupported_sources"&&metric.candidate>metric.baseline) regression=true;
    }
    auto output=measured; output.eligible=improved&&!regression; return output;
  } catch(const std::exception&) { return rejected("EVALUATION_INVALID","Evaluation failed strict frozen validation."); }
}
Result<EvolutionTransition> plan_transition(const EvolutionCandidate& c,const ActiveArtifact& active,std::string action,Instant now,
 std::optional<EvaluationResult> evaluation,std::optional<Id> fresh_holdout) {
  try {
    (void)Json(c); (void)Json(active); payload(c.target,c.payload); payload(active.key,active.payload);
    if(Json(c.target)!=Json(active.key)||c.target.artifact_kind!=c.artifact_kind||c.scope.has_value()!=c.target.scope.has_value()||(c.scope&&Json(*c.scope)!=Json(*c.target.scope))) return rejected("REVISION_CONFLICT","Candidate artifact target or scope changed.");
    if(active.revision==std::numeric_limits<Revision>::max()) return rejected("REVISION_CONFLICT","Artifact revision exhausted.");
    EvolutionTransition transition{c.candidate_id,c.revision,c.target,active.revision,action,{},{},{}};
    const bool owns=c.activation&&active.candidate_id==c.candidate_id&&active.revision==c.activation->limited_artifact_revision;
    if(action=="evaluate") {
      if(c.state!="proposed"||active.revision!=c.base_revision||evaluation) return rejected("INVALID_TRANSITION","Only a proposed current-baseline candidate can start evaluation.");
      transition.holdout_id=c.holdout_id;
    } else if(action=="record_evaluation") {
      if(c.state!="evaluating"||!evaluation||active.revision!=c.base_revision||evaluation->baseline_revision!=c.base_revision) return rejected("INVALID_TRANSITION","Trusted evaluation does not match the evaluating baseline.");
      (void)Json(*evaluation); transition.evaluation=std::move(evaluation); transition.holdout_id=c.holdout_id;
    } else if(action=="activate") {
      if(c.state!="eligible"||!c.evaluation||!safe_measurement(*c.evaluation)||active.revision!=c.base_revision||c.evaluation->baseline_revision!=c.base_revision) return rejected("INVALID_TRANSITION","Activation requires a safe eligible current-baseline holdout.");
    } else if(action=="promote") {
      if(c.state!="limited"||!owns) return rejected("REVISION_CONFLICT","Limited activation is no longer current.");
      if(now>=c.activation->expires_at||!evaluation||!fresh_holdout||*fresh_holdout==c.holdout_id||!safe_measurement(*evaluation)||!c.evaluation||
         evaluation->experiment_id==c.evaluation->experiment_id||evaluation->manifest_sha256==c.evaluation->manifest_sha256||evaluation->baseline_revision!=c.base_revision||evaluation->candidate_revision!=active.revision)
        return rejected("INVALID_TRANSITION","Promotion requires a fresh safe limited-trial holdout before expiry.");
      transition.evaluation=std::move(evaluation); transition.holdout_id=std::move(fresh_holdout);
    } else if(action=="rollback"||action=="expire") {
      if(!owns) return rejected("REVISION_CONFLICT","A newer active candidate cannot be overwritten.");
      if(action=="rollback"&&(c.state!="limited"&&c.state!="promoted")) return rejected("INVALID_TRANSITION","Only active limited or promoted candidates can roll back.");
      if(action=="expire"&&(c.state!="limited"||now<c.activation->expires_at)) return rejected("INVALID_TRANSITION","A limited trial has not expired.");
    } else if(action=="reject") {
      if(c.state!="proposed"&&c.state!="evaluating"&&c.state!="eligible") return rejected("INVALID_TRANSITION","This candidate cannot be rejected.");
    } else return rejected("INVALID_TRANSITION","Unknown evolution transition.");
    (void)Json(transition); return transition;
  } catch(const std::exception&) { return rejected("INVALID_TRANSITION","Evolution failed strict artifact validation."); }
}
EvolutionController::EvolutionController(IStateRepository& state,IClock& clock):state_(state),clock_(clock){}
Task<Result<CommitResult<EvolutionTransitionResult>>> EvolutionController::apply(const CommandContext& command,const EvolutionCandidate& candidate,
 const ActiveArtifact& active,std::string action,std::optional<EvaluationResult> evaluation,std::optional<Id> fresh_holdout) {
  if(clock_.now_utc()>=command.deadline_at||clock_.now_utc()>=command.owner.expires_at||!command.owner.fence) co_return rejected("DEADLINE_EXCEEDED","Owner lease or command deadline expired.");
  auto planned=plan_transition(candidate,active,std::move(action),clock_.now_utc(),std::move(evaluation),std::move(fresh_holdout));
  if(std::holds_alternative<Error>(planned)) co_return std::get<Error>(planned);
  co_return co_await state_.transition_evolution(command,std::get<EvolutionTransition>(planned));
}
}
