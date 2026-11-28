#include "qq/adapters/onebot_gateway.hpp"
namespace qq::adapters {
struct OneBotGateway::Impl {};
OneBotGateway::OneBotGateway(boost::asio::any_io_executor,IClock&,IRuntime&,OneBotOptions):impl_(std::make_shared<Impl>()){}
OneBotGateway::~OneBotGateway()=default;
Task<Status> OneBotGateway::run(std::stop_token){co_return Error{"NOT_READY","OneBot gateway not implemented",false,{}};}
std::uint16_t OneBotGateway::port()const noexcept{return 0;}
bool OneBotGateway::connected()const noexcept{return false;}
Task<Result<SendOutcome>> OneBotGateway::send(const SendRequest&,std::stop_token){co_return Error{"NOT_READY","OneBot gateway not implemented",false,{}};}
}
