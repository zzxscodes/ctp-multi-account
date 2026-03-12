#ifndef CTP_MULTI_ACCOUNT_SESSION_H
#define CTP_MULTI_ACCOUNT_SESSION_H

#include "ctp_multi_account/protocol.h"
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace ctp {
namespace server {

class TcpServer;
class CtpTraderAdapter;
class ServerApp;

class Session {
 public:
  Session(int fd, TcpServer* server, ServerApp* app);
  ~Session();
  int fd() const { return fd_; }
  const std::string& peer_addr() const { return peer_addr_; }
  void set_user_id(const std::string& uid) { user_id_ = uid; }
  const std::string& user_id() const { return user_id_; }
  void set_trader(CtpTraderAdapter* t) { trader_ = t; }
  CtpTraderAdapter* trader() const { return trader_; }

  void start();
  void send(const protocol::Message& msg);
  void send_raw(const void* data, uint32_t len);
  void close();

  bool read_available();  // return false on close/error

 private:
  void dispatch(const protocol::Message& msg);
  bool read_one_message();

  int fd_;
  TcpServer* server_;
  ServerApp* app_;
  std::string peer_addr_;
  std::string user_id_;
  CtpTraderAdapter* trader_{nullptr};
  std::vector<char> read_buf_;
  std::deque<std::vector<char>> write_queue_;
  uint32_t next_len_{0};
};

}  // namespace server
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_SESSION_H
