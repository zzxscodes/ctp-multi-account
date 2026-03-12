#ifndef CTP_MULTI_ACCOUNT_SERVER_APP_H
#define CTP_MULTI_ACCOUNT_SERVER_APP_H

#include "ctp_multi_account/protocol.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ctp {
namespace server {

class Session;
class TcpServer;
class CtpMdAdapter;
class CtpTraderAdapter;

class ServerApp {
 public:
  ServerApp(uint16_t port,
            const std::string& md_front = "tcp://182.254.243.31:40011");
  ~ServerApp();
  bool start();
  void run();

  void on_login_req(Session* s, const protocol::LoginReqBody& body);
  void on_order_req(Session* s, const protocol::OrderReqBody& body);
  void on_cancel_req(Session* s, const protocol::CancelReqBody& body);
  void on_query_req(Session* s, const protocol::QueryReqBody& body);
  void on_control_req(Session* s, const protocol::ControlReqBody& body);
  void on_sub_md_req(Session* s, const protocol::SubMarketDataReqBody& body);

  void unregister_session(Session* s);

 private:
  void ensure_md_connected_and_logged_in(const protocol::LoginReqBody& body);

  uint16_t port_;
  std::string md_front_;
  std::unique_ptr<TcpServer> server_;
  std::unique_ptr<CtpMdAdapter> md_;
  std::unordered_map<std::string, std::unique_ptr<CtpTraderAdapter>> traders_;
  std::unordered_map<std::string, std::vector<Session*>> sessions_by_user_;
  std::unordered_map<std::string, std::vector<Session*>> md_subscribers_by_instrument_;
};

}  // namespace server
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_SERVER_APP_H
