#ifndef CTP_MULTI_ACCOUNT_TCP_SERVER_H
#define CTP_MULTI_ACCOUNT_TCP_SERVER_H

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

struct sockaddr_in;

namespace ctp {
namespace server {

class Session;

class TcpServer {
 public:
  using SessionFactory = std::function<std::unique_ptr<Session>(int fd, sockaddr_in* peer)>;
  TcpServer(uint16_t port, SessionFactory factory);
  ~TcpServer();
  bool start();
  void stop();
  void run();  // blocking accept loop
  void remove_session(int fd);

 private:
  uint16_t port_;
  SessionFactory factory_;
  int listen_fd_{-1};
  bool running_{false};
  std::unordered_map<int, std::unique_ptr<Session>> sessions_;
};

}  // namespace server
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_TCP_SERVER_H
