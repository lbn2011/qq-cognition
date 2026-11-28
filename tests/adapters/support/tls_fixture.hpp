#pragma once
#include "http_fixture.hpp"
#include <boost/asio/ssl.hpp>
#include <boost/beast/ssl.hpp>
#include <openssl/ec.h>
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <openssl/x509v3.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
namespace qq::test {
// The private key exists only in this fixture's process. Only its public certificate is written.
class TlsHttpFixture {
 public:
  explicit TlsHttpFixture(std::string dns_name="localhost"):tls_(net::ssl::context::tls_server),acceptor_(io_,Tcp::endpoint{net::ip::make_address("127.0.0.1"),0}){
    auto require=[](bool value){if(!value)throw std::runtime_error("TLS fixture certificate setup failed");};
    std::unique_ptr<EVP_PKEY_CTX,decltype(&EVP_PKEY_CTX_free)> key_context(EVP_PKEY_CTX_new_id(EVP_PKEY_EC,nullptr),EVP_PKEY_CTX_free);require(key_context!=nullptr);require(EVP_PKEY_keygen_init(key_context.get())>0);require(EVP_PKEY_CTX_set_ec_paramgen_curve_nid(key_context.get(),NID_X9_62_prime256v1)>0);
    EVP_PKEY* raw_key=nullptr;require(EVP_PKEY_keygen(key_context.get(),&raw_key)>0);std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> key(raw_key,EVP_PKEY_free);
    std::unique_ptr<X509,decltype(&X509_free)> cert(X509_new(),X509_free);require(cert!=nullptr);require(X509_set_version(cert.get(),2)==1);require(ASN1_INTEGER_set(X509_get_serialNumber(cert.get()),1)==1);require(X509_gmtime_adj(X509_getm_notBefore(cert.get()),-60)!=nullptr);require(X509_gmtime_adj(X509_getm_notAfter(cert.get()),3600)!=nullptr);require(X509_set_pubkey(cert.get(),key.get())==1);
    auto* subject=X509_get_subject_name(cert.get());require(X509_NAME_add_entry_by_txt(subject,"CN",MBSTRING_ASC,reinterpret_cast<const unsigned char*>(dns_name.c_str()),-1,-1,0)==1);require(X509_set_issuer_name(cert.get(),subject)==1);
    auto extension=[&](int nid,std::string value){std::unique_ptr<X509_EXTENSION,decltype(&X509_EXTENSION_free)> ext(X509V3_EXT_conf_nid(nullptr,nullptr,nid,value.data()),X509_EXTENSION_free);require(ext!=nullptr);require(X509_add_ext(cert.get(),ext.get(),-1)==1);};
    extension(NID_basic_constraints,"critical,CA:TRUE");extension(NID_key_usage,"critical,digitalSignature,keyCertSign");extension(NID_subject_alt_name,"DNS:"+dns_name);require(X509_sign(cert.get(),key.get(),EVP_sha256())>0);
    require(SSL_CTX_use_certificate(tls_.native_handle(),cert.get())==1);require(SSL_CTX_use_PrivateKey(tls_.native_handle(),key.get())==1);require(SSL_CTX_check_private_key(tls_.native_handle())==1);
    std::array<unsigned char,16> random{};require(RAND_bytes(random.data(),static_cast<int>(random.size()))==1);std::string suffix;constexpr char digits[]="0123456789abcdef";for(auto byte:random){suffix+=digits[byte>>4];suffix+=digits[byte&15];}
    directory_=std::filesystem::temp_directory_path()/("qq-cognition-test-ca-"+suffix);require(std::filesystem::create_directory(directory_));certificate_=directory_/"ca.pem";
    std::unique_ptr<BIO,decltype(&BIO_free)> pem(BIO_new(BIO_s_mem()),BIO_free);require(pem!=nullptr);require(PEM_write_bio_X509(pem.get(),cert.get())==1);BUF_MEM* buffer=nullptr;BIO_get_mem_ptr(pem.get(),&buffer);require(buffer!=nullptr);
    {std::ofstream file(certificate_,std::ios::binary);file.write(buffer->data,static_cast<std::streamsize>(buffer->length));require(file.good());}
    net::co_spawn(io_,accept(),[](std::exception_ptr){});thread_=std::jthread([this]{io_.run();});
  }
  ~TlsHttpFixture(){io_.stop();if(thread_.joinable())thread_.join();std::error_code ignored;std::filesystem::remove(certificate_,ignored);std::filesystem::remove(directory_,ignored);}
  TlsHttpFixture(const TlsHttpFixture&)=delete;TlsHttpFixture& operator=(const TlsHttpFixture&)=delete;
  std::string url()const{return "https://localhost:"+std::to_string(acceptor_.local_endpoint().port())+"/v1/chat/completions";}
  std::string ca_file()const{return certificate_.string();}
  std::vector<HttpFixture::Request> requests()const{std::lock_guard lock(mutex_);return requests_;}
 private:
  net::io_context io_;net::ssl::context tls_;Tcp::acceptor acceptor_;std::filesystem::path directory_,certificate_;mutable std::mutex mutex_;std::vector<HttpFixture::Request> requests_;std::jthread thread_;
  Task<void> accept(){while(acceptor_.is_open()){boost::system::error_code ec;auto socket=co_await acceptor_.async_accept(net::redirect_error(net::use_awaitable,ec));if(ec)co_return;net::co_spawn(io_,serve(std::move(socket)),[](std::exception_ptr){});}}
  Task<void> serve(Tcp::socket socket){
    boost::beast::ssl_stream<boost::beast::tcp_stream> stream(std::move(socket),tls_);boost::system::error_code ec;boost::beast::get_lowest_layer(stream).expires_after(std::chrono::seconds{5});co_await stream.async_handshake(net::ssl::stream_base::server,net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
    boost::beast::flat_buffer buffer;http::request_parser<http::string_body> parser;parser.body_limit(1048576);co_await http::async_read(stream,buffer,parser,net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
    {std::lock_guard lock(mutex_);requests_.push_back(parser.release());}
    http::response<http::string_body> response{http::status::ok,11};response.set(http::field::content_type,"application/json");response.body()=completion().dump();response.prepare_payload();co_await http::async_write(stream,response,net::redirect_error(net::use_awaitable,ec));
  }
};
}
