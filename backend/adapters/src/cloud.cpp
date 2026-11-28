#include "qq/adapters/cloud.hpp"
#include "net.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>
#include <set>
namespace qq::adapters {
namespace net=boost::asio;
namespace {
Error invalid_output(){return {"INVALID_MODEL_OUTPUT","Provider returned an invalid or incomplete result",false,{}};}
bool schema_syntax(const Json& schema,unsigned depth=0){
  if(depth>16||!schema.is_object()||!schema.contains("type")||!schema["type"].is_string())return false;
  static const std::set<std::string> keys{"type","properties","required","additionalProperties","items","minItems","maxItems","minLength","maxLength","minimum","maximum","enum","description","title"};
  for(auto it=schema.begin();it!=schema.end();++it)if(!keys.contains(it.key()))return false;
  const auto type=schema["type"].get<std::string>();
  if(type!="object"&&type!="array"&&type!="string"&&type!="number"&&type!="integer"&&type!="boolean"&&type!="null")return false;
  for(const auto* key:{"minItems","maxItems","minLength","maxLength"})if(schema.contains(key)&&(!schema[key].is_number_integer()||schema[key].get<double>()<0||schema[key].get<double>()>1048576))return false;
  for(const auto* key:{"minimum","maximum"})if(schema.contains(key)&&(!schema[key].is_number()||!std::isfinite(schema[key].get<double>())))return false;
  if(schema.contains("enum")&&(!schema["enum"].is_array()||schema["enum"].empty()||schema["enum"].size()>128))return false;
  if(type=="object"){
    if(!schema.contains("properties")||!schema["properties"].is_object()||schema["properties"].size()>128)return false;
    if(schema.contains("additionalProperties")&&!schema["additionalProperties"].is_boolean())return false;
    for(const auto& value:schema["properties"])if(!schema_syntax(value,depth+1))return false;
    if(schema.contains("required")){
      if(!schema["required"].is_array())return false;std::set<std::string> seen;
      for(const auto& key:schema["required"])if(!key.is_string()||!schema["properties"].contains(key.get<std::string>())||!seen.insert(key.get<std::string>()).second)return false;
    }
  }else if(schema.contains("properties")||schema.contains("required")||schema.contains("additionalProperties"))return false;
  if(type=="array"){if(!schema.contains("items")||!schema_syntax(schema["items"],depth+1))return false;}else if(schema.contains("items"))return false;
  return true;
}
bool native_schema(const Json& schema){
  const auto type=schema.at("type").get<std::string>();
  if(type=="object"){
    if(!schema.contains("additionalProperties")||schema["additionalProperties"]!=false||!schema.contains("required")||schema["required"].size()!=schema["properties"].size())return false;
    for(const auto& child:schema["properties"])if(!native_schema(child))return false;
  }
  if(type=="array"&&!native_schema(schema["items"]))return false;
  return true;
}
bool matches(const Json& schema,const Json& value,unsigned depth=0){
  if(depth>16)return false;const auto type=schema.at("type").get<std::string>();
  if(schema.contains("enum")&&std::find(schema["enum"].begin(),schema["enum"].end(),value)==schema["enum"].end())return false;
  if(type=="object"){
    if(!value.is_object())return false;
    if(schema.contains("required"))for(const auto& key:schema["required"])if(!value.contains(key.get<std::string>()))return false;
    for(auto it=value.begin();it!=value.end();++it){
      if(schema["properties"].contains(it.key())){if(!matches(schema["properties"][it.key()],it.value(),depth+1))return false;}
      else if(schema.contains("additionalProperties")&&schema["additionalProperties"]==false)return false;
    }
  }else if(type=="array"){
    if(!value.is_array()||(schema.contains("minItems")&&value.size()<schema["minItems"].get<std::size_t>())||(schema.contains("maxItems")&&value.size()>schema["maxItems"].get<std::size_t>()))return false;
    for(const auto& item:value)if(!matches(schema["items"],item,depth+1))return false;
  }else if(type=="string"){
    if(!value.is_string())return false;const auto& text=value.get_ref<const std::string&>();
    const auto count=static_cast<std::size_t>(std::count_if(text.begin(),text.end(),[](unsigned char c){return (c&0xc0)!=0x80;}));
    if((schema.contains("minLength")&&count<schema["minLength"].get<std::size_t>())||(schema.contains("maxLength")&&count>schema["maxLength"].get<std::size_t>()))return false;
  }else if(type=="boolean"){if(!value.is_boolean())return false;}
  else if(type=="null"){if(!value.is_null())return false;}
  else{
    if(!value.is_number()||(type=="integer"&&!value.is_number_integer()))return false;const double number=value.get<double>();
    if(!std::isfinite(number)||(schema.contains("minimum")&&number<schema["minimum"].get<double>())||(schema.contains("maximum")&&number>schema["maximum"].get<double>()))return false;
  }
  return true;
}
Result<Json> provider_request(const ModelRequest& request,const ModelCapabilities& capabilities){
  try{
    (void)Json(request);
    if(!schema_syntax(request.response_schema))return Error{"INVALID_SCHEMA","Unsupported or empty response schema",false,{}};
    if(!request.tools.empty()&&!capabilities.tools)return Error{"CAPABILITY_UNAVAILABLE","Provider does not support tools",false,{}};
    Json messages=Json::array();std::set<Id> outstanding,used_calls;
    for(const auto& message:request.messages){
      if(message.role!="tool"&&!outstanding.empty())return Error{"INVALID_REQUEST","Tool results must pair with assistant calls",false,{}};
      Json wire{{"role",message.role}};if(message.content)wire["content"]=*message.content;else wire["content"]=nullptr;
      if(message.role=="tool"){
        if(!message.tool_call_id||!outstanding.erase(*message.tool_call_id))return Error{"INVALID_REQUEST","Orphan or duplicate tool result",false,{}};
        wire["tool_call_id"]=*message.tool_call_id;
      }
      if(message.tool_calls){
        if(message.role!="assistant")return Error{"INVALID_REQUEST","Tool calls require assistant history",false,{}};
        wire["tool_calls"]=Json::array();
        for(const auto& call:*message.tool_calls){
          if(!used_calls.insert(call.id).second)return Error{"INVALID_REQUEST","Duplicate tool call identity",false,{}};
          outstanding.insert(call.id);wire["tool_calls"].push_back({{"id",call.id},{"type","function"},{"function",{{"name",call.name},{"arguments",call.arguments.dump()}}}});
        }
      }
      messages.push_back(std::move(wire));
    }
    if(!outstanding.empty())return Error{"INVALID_REQUEST","Missing tool result",false,{}};
    const bool strict=capabilities.json_schema&&request.response_schema["type"]=="object"&&native_schema(request.response_schema);
    if(!strict)messages.insert(messages.begin(),Json{{"role","system"},{"content","Return only a JSON value matching this schema, without markdown or explanations: "+request.response_schema.dump()}});
    const auto output=std::min(request.budget.max_output_tokens,capabilities.max_output_tokens);
    if(output==0||request.budget.max_input_tokens==0)return Error{"BUDGET_EXHAUSTED","No model token reservation remains",false,{}};
    Json body{{"model",capabilities.model_id},{"messages",std::move(messages)},{"max_tokens",output},{"stream",capabilities.streaming}};
    if(capabilities.streaming)body["stream_options"]={{"include_usage",true}};
    if(strict)body["response_format"]={{"type","json_schema"},{"json_schema",{{"name","qq_terminal"},{"strict",true},{"schema",request.response_schema}}}};
    if(!request.tools.empty()){
      body["tools"]=Json::array();
      for(const auto& tool:request.tools)body["tools"].push_back({{"type","function"},{"function",{{"name",tool.name},{"description",tool.description},{"parameters",tool.input_schema}}}});
      body["parallel_tool_calls"]=false;
    }
    return body;
  }catch(const std::exception&){return Error{"INVALID_REQUEST","Invalid bounded model request",false,{}};}
}
class Decoder {
 public:
  Decoder(const ModelRequest& r,const DeltaSink& d):request_(r),sink_(d){}
  Status bytes(std::string_view bytes,bool streaming){
    streaming_=streaming;
    if(!streaming){raw_.append(bytes);return std::monostate{};}
    for(char c:bytes){if(c=='\n'){if(!line_.empty()&&line_.back()=='\r')line_.pop_back();auto status=line();line_.clear();if(std::holds_alternative<Error>(status))return status;}else{line_+=c;if(line_.size()>1048576)return invalid_output();}}
    return std::monostate{};
  }
  Result<ModelResponse> finish(){
    try{
      if(streaming_){if(!done_||!line_.empty()||!event_.empty())return invalid_output();}
      else{auto status=chunk(detail::bounded_json(raw_),false);if(auto error=std::get_if<Error>(&status))return *error;}
      if(reason_=="tool_calls"){
        if(request_.tools.empty()||calls_.empty()||calls_.size()>2)return invalid_output();
        std::set<Id> identities;
        for(const auto& [index,call]:calls_){
          if(index!=response_.tool_calls.size()||call.id.empty()||call.name.empty()||!identities.insert(call.id).second)return invalid_output();
          ToolCall parsed{call.id,call.name,detail::bounded_json(call.arguments)};(void)Json(parsed);response_.tool_calls.push_back(std::move(parsed));
        }
      }else{
        if(reason_!="stop"||!calls_.empty()||response_.text.empty())return invalid_output();
        auto value=detail::bounded_json(response_.text);if(value.is_null()||!matches(request_.response_schema,value))return invalid_output();response_.structured=std::move(value);
      }
      response_.finish_reason=reason_;
      if(!usage_){response_.input_tokens=request_.budget.max_input_tokens;response_.output_tokens=request_.budget.max_output_tokens;}
      try{(void)Json(response_);}catch(const std::exception&){return Error{"CONTRACT_REJECTED","Validated model result rejected by frozen DTO contract",false,{}};}
      if(sink_){auto status=sink_({request_.request_id,{},true});if(auto error=std::get_if<Error>(&status))return *error;}
      return response_;
    }catch(const std::exception&){return invalid_output();}
  }
 private:
  struct Call {std::string id,name,arguments;};
  const ModelRequest& request_;const DeltaSink& sink_;ModelResponse response_;std::map<std::size_t,Call> calls_;
  std::string raw_,line_,event_,reason_;bool streaming_{},done_{},usage_{};
  Status line(){
    if(line_.empty()){
      if(event_.empty())return std::monostate{};
      auto event=std::move(event_);event_.clear();if(!event.empty()&&event.back()=='\n')event.pop_back();
      if(event=="[DONE]"){if(done_)return invalid_output();done_=true;return std::monostate{};}
      if(done_)return invalid_output();
      try{return chunk(detail::bounded_json(event),true);}catch(const std::exception&){return invalid_output();}
    }
    if(line_.front()==':')return std::monostate{};
    if(line_.starts_with("data:")){auto value=std::string_view{line_}.substr(5);if(value.starts_with(' '))value.remove_prefix(1);event_.append(value);event_+='\n';}
    return std::monostate{};
  }
  Status chunk(const Json& json,bool streaming){
    if(!json.is_object())return invalid_output();
    if(json.contains("usage")&&!json["usage"].is_null()){
      const auto& usage=json["usage"];
      for(const auto* key:{"prompt_tokens","completion_tokens"})if(!usage.contains(key)||!usage[key].is_number_integer()||usage[key].get<double>()<0||usage[key].get<double>()>4294967295.0)return invalid_output();
      response_.input_tokens=usage["prompt_tokens"].get<std::uint32_t>();response_.output_tokens=usage["completion_tokens"].get<std::uint32_t>();usage_=true;
    }
    if(!json.contains("choices")||!json["choices"].is_array()||json["choices"].size()>1)return invalid_output();
    if(json["choices"].empty())return usage_?Status{std::monostate{}}:Status{invalid_output()};
    const auto& choice=json["choices"][0];if(choice.value("index",0)!=0)return invalid_output();
    const auto& message=choice.at(streaming?"delta":"message");if(!message.is_object())return invalid_output();
    if(message.contains("refusal")&&!message["refusal"].is_null())return invalid_output();
    if(message.contains("content")&&!message["content"].is_null()){
      if(!message["content"].is_string()||!reason_.empty())return invalid_output();auto text=message["content"].get<std::string>();response_.text+=text;
      if(response_.text.size()>1048576)return invalid_output();
      if(sink_&&!text.empty()){auto status=sink_({request_.request_id,std::move(text),false});if(std::holds_alternative<Error>(status))return status;}
    }
    if(message.contains("tool_calls")){
      if(!message["tool_calls"].is_array()||message["tool_calls"].size()>2||!reason_.empty())return invalid_output();
      std::size_t next=0;
      for(const auto& tool:message["tool_calls"]){
        const auto index=streaming?tool.at("index").get<std::size_t>():next++;if(index>=2)return invalid_output();auto& call=calls_[index];
        if(tool.contains("id")){if(!tool["id"].is_string()||!call.id.empty())return invalid_output();call.id=tool["id"].get<std::string>();}
        if(tool.contains("type")&&tool["type"]!="function")return invalid_output();
        if(tool.contains("function")){const auto& function=tool["function"];for(const auto* key:{"name","arguments"})if(function.contains(key)){if(!function[key].is_string())return invalid_output();(std::string_view{key}=="name"?call.name:call.arguments)+=function[key].get<std::string>();}}
        if(call.id.size()>256||call.name.size()>64||call.arguments.size()>1048576)return invalid_output();
      }
    }
    if(choice.contains("finish_reason")&&!choice["finish_reason"].is_null()){
      if(!choice["finish_reason"].is_string()||!reason_.empty())return invalid_output();reason_=choice["finish_reason"].get<std::string>();
      if(reason_!="stop"&&reason_!="tool_calls")return invalid_output();
    }
    return std::monostate{};
  }
};
}
struct CloudModelClient::Impl {
  net::any_io_executor owner;IClock& clock;CloudOptions options;
  Impl(net::any_io_executor ex,IClock& c,CloudOptions o):owner(net::make_strand(ex)),clock(c),options(std::move(o)){}
  Task<Result<ModelResponse>> generate(ModelRequest request,DeltaSink sink,std::stop_token stop){
    if(stop.stop_requested())co_return Error{"CANCELLED","Model request cancelled",false,{}};
    const auto timeout=std::min({options.request_timeout,request.deadline_at-clock.now_utc(),std::chrono::milliseconds{request.budget.max_wall_ms}});
    if(timeout.count()<=0)co_return Error{"DEADLINE_EXCEEDED","Model deadline reached",false,{}};
    auto body=provider_request(request,options.capabilities);if(auto error=std::get_if<Error>(&body))co_return *error;
    const auto expires=clock.now_tick()+timeout;Decoder decoder{request,sink};
    auto response=co_await detail::http_request(owner,{options.endpoint,options.bearer_token,std::get<Json>(body).dump(),options.ca_file,options.max_response_bytes,timeout},stop,[&](std::string_view bytes,bool streaming){return decoder.bytes(bytes,streaming);});
    if(auto error=std::get_if<Error>(&response))co_return *error;
    const auto& http=std::get<detail::HttpResponse>(response);
    if(http.status!=200){
      const bool retry=http.status==429||(http.status>=500&&http.status<=599);
      if(!retry)co_return Error{http.status==401||http.status==403?"PROVIDER_AUTH":"PROVIDER_REJECTED","Provider rejected the request",false,{}};
      std::chrono::milliseconds delay{250};
      if(auto found=http.headers.find("retry-after");found!=http.headers.end()){
        std::uint64_t seconds{};const auto& value=found->second;const auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),seconds);
        if(error!=std::errc{}||end!=value.data()+value.size()||seconds>86400)co_return Error{"RATE_LIMITED","Provider retry delay is unsupported or too long",false,{}};
        delay=std::chrono::milliseconds{seconds*1000};
      }
      if(delay>=expires-clock.now_tick())co_return Error{"DEADLINE_EXCEEDED","Provider retry delay exceeds remaining deadline",false,{}};
      if(delay.count()>0){
        auto timer=std::make_shared<net::steady_timer>(owner,delay);std::stop_callback callback{stop,[timer,ex=owner]{net::post(ex,[timer]{timer->cancel();});}};
        boost::system::error_code ec;co_await timer->async_wait(net::redirect_error(net::use_awaitable,ec));
      }
      if(stop.stop_requested())co_return Error{"CANCELLED","Model request cancelled",false,{}};
      co_return Error{http.status==429?"PROVIDER_RATE_LIMITED":"PROVIDER_5XX","Provider temporarily unavailable",true,{}};
    }
    if(stop.stop_requested())co_return Error{"CANCELLED","Model request cancelled",false,{}};
    if(clock.now_tick()>=expires)co_return Error{"DEADLINE_EXCEEDED","Model deadline reached",false,{}};
    co_return decoder.finish();
  }
};
CloudModelClient::CloudModelClient(net::any_io_executor ex,IClock& clock,CloudOptions options):impl_(std::make_shared<Impl>(ex,clock,std::move(options))){}
CloudModelClient::~CloudModelClient()=default;
ModelCapabilities CloudModelClient::capabilities()const{return impl_->options.capabilities;}
Task<Result<ModelResponse>> CloudModelClient::generate(const ModelRequest& request,const DeltaSink& sink,std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->generate(request,sink,stop),net::use_awaitable);}
}
