#ifndef __COMMON_WEBSOCKET_H
#define __COMMON_WEBSOCKET_H

#include <boost/asio.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/asio/execution_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast.hpp>
#include <boost/beast/ssl.hpp>
#include <memory>
#include <map>
#include <string>

namespace cpphttp {

namespace asio = boost::asio;
namespace beast = boost::beast;
using tcp = asio::ip::tcp;
namespace websocket = beast::websocket;
namespace http = beast::http;

class WebSocketDetailInterface;

class WebSocket {
 public:
  WebSocket();
  WebSocket(const std::string &uri, const std::map<std::string, std::string> &headers = {});
  int add_uri(const std::string &uri);
  int add_header(const std::string &header_name, const std::string &header_value);
  asio::awaitable<void> connect();
  asio::awaitable<std::string> read();
  asio::awaitable<void> write(const std::string &msg);
  asio::awaitable<void> close();

 private:
  bool m_is_ssl;
  std::string m_host;
  int m_port;
  std::string m_path;
  std::map<std::string, std::string> m_headers;
  std::unique_ptr<WebSocketDetailInterface> m_ws_detail;
};

class WebSocketDetailInterface {
  public:
    virtual ~WebSocketDetailInterface() {}
    virtual asio::awaitable<void> connect() = 0;
    virtual asio::awaitable<std::string> read() = 0;
    virtual asio::awaitable<void> write(const std::string &msg) = 0;
    virtual asio::awaitable<void> close() = 0;
    virtual asio::awaitable<void> async_handshake() = 0;
};

template <typename WsSocketType>
class WebSocketDetail : public WebSocketDetailInterface {
 public:
  WebSocketDetail(const std::string &host, int port, const std::string &path, const std::map<std::string, std::string> &headers)
      : m_host(host), m_port(port), m_path(path), m_headers(headers){};
  ~WebSocketDetail() {}

  virtual asio::awaitable<void> connect() { co_return; }

  asio::awaitable<std::string> read();
  asio::awaitable<void> write(const std::string &msg);
  asio::awaitable<void> close();

  asio::awaitable<void> async_handshake() {
    this->m_ws->set_option(websocket::stream_base::decorator(
      [this](websocket::request_type& req) {
        for (const auto& [key, value] : m_headers) {
          req.set(key, value);
        }
      }
    ));

    // 构建正确的主机名格式（host:port 或 host）
    std::string host_header = m_host;
    if (m_port != 80 && m_port != 443 && m_port != 0) {
      host_header += ":" + std::to_string(m_port);
    }

    co_await this->m_ws->async_handshake(host_header, this->m_path, boost::asio::use_awaitable);
  }

 protected:
 
  const std::string m_host;
  const int m_port;
  const std::string m_path;
  std::map<std::string, std::string> m_headers;

  std::unique_ptr<WsSocketType> m_ws;
};

class WebSocketDetailWS : public WebSocketDetail<beast::websocket::stream<asio::ip::tcp::socket>> {
 public:
  WebSocketDetailWS(const std::string &host, int port, const std::string &path, const std::map<std::string, std::string> &headers)
      : WebSocketDetail<beast::websocket::stream<asio::ip::tcp::socket>>(host, port, path, headers){};
  asio::awaitable<void> connect() override;
};

class WebSocketDetailWSS : public WebSocketDetail<beast::websocket::stream<asio::ssl::stream<asio::ip::tcp::socket>>> {
 public:
  WebSocketDetailWSS(const std::string &host, int port, const std::string &path, const std::map<std::string, std::string> &headers)
      : WebSocketDetail<beast::websocket::stream<asio::ssl::stream<asio::ip::tcp::socket>>>(host, port, path, headers){};
  asio::awaitable<void> connect() override;
};

}  // namespace Common

#endif
