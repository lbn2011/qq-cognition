#include "qq/adapters/cloud.hpp"
namespace qq::adapters {
struct CloudModelClient::Impl { ModelCapabilities capabilities; };
CloudModelClient::CloudModelClient(boost::asio::any_io_executor,IClock&,CloudOptions options):impl_(std::make_shared<Impl>(Impl{std::move(options.capabilities)})){}
CloudModelClient::~CloudModelClient()=default;
ModelCapabilities CloudModelClient::capabilities() const{return impl_->capabilities;}
Task<Result<ModelResponse>> CloudModelClient::generate(const ModelRequest&,const DeltaSink&,std::stop_token){co_return Error{"PROVIDER_UNAVAILABLE","Cloud adapter not implemented",false,{}};}
}
