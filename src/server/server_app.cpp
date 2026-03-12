#include "ctp_multi_account/server_app.h"
#include "ctp_multi_account/session.h"
#include "ctp_multi_account/tcp_server.h"
#include "ctp_multi_account/ctp_md_adapter.h"
#include "ctp_multi_account/ctp_trader_adapter.h"
#include "ctp_multi_account/logging.h"
#include "ctp_multi_account/protocol.h"
#include <memory>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <algorithm>

namespace ctp {
namespace server {

using namespace ctp::protocol;

ServerApp::ServerApp(uint16_t port, const std::string& md_front)
    : port_(port), md_front_(md_front) {}

ServerApp::~ServerApp() {
  traders_.clear();
  md_.reset();
  server_.reset();
}

void ServerApp::ensure_md_connected_and_logged_in(const protocol::LoginReqBody& body) {
  if (!md_) return;
  // Best-effort: login once with the same account credentials.
  // For real production you may want a dedicated market data account.
  if (!body.front_md.empty() && body.front_md != md_front_) {
    // Current demo keeps one MD instance; changing front requires restart.
    CTP_LOG_WARN("MD front differs from server MD front; current MD front={}", md_front_);
  }
  if (!body.broker_id.empty() && !body.user_id.empty() && !body.password.empty()) {
    md_->login(body.broker_id, body.user_id, body.password);
  }
}

bool ServerApp::start() {
  md_ = std::make_unique<CtpMdAdapter>(md_front_);
  md_->init();
  md_->set_market_data_callback([this](const CThostFtdcDepthMarketDataField& md) {
    protocol::MarketDataBody out;
    out.instrument_id = md.InstrumentID;
    out.exchange_id = md.ExchangeID;
    out.last_price = md.LastPrice;
    out.bid_price1 = md.BidPrice1;
    out.bid_volume1 = md.BidVolume1;
    out.ask_price1 = md.AskPrice1;
    out.ask_volume1 = md.AskVolume1;
    out.update_time = md.UpdateTime;
    out.update_millisec = md.UpdateMillisec;

    protocol::Message m;
    m.type = protocol::MsgType::MarketData;
    protocol::serialize_market_data(out, m.body);

    auto it = md_subscribers_by_instrument_.find(out.instrument_id);
    if (it != md_subscribers_by_instrument_.end()) {
      for (Session* s : it->second) s->send(m);
    }
  });

  auto factory = [this](int fd, sockaddr_in* peer) {
    (void)peer;
    return std::make_unique<Session>(fd, server_.get(), this);
  };
  server_ = std::make_unique<TcpServer>(port_, factory);
  if (!server_->start()) return false;
  return true;
}

void ServerApp::run() {
  server_->run();
}

void ServerApp::on_login_req(Session* s, const protocol::LoginReqBody& body) {
  const std::string uid = body.user_id;
  if (uid.empty()) {
    protocol::LoginRspBody rsp;
    rsp.error_id = -1;
    rsp.error_msg = "user_id empty";
    protocol::Message msg;
    msg.type = protocol::MsgType::LoginRsp;
    serialize_login_rsp(rsp, msg.body);
    s->send(msg);
    return;
  }
  auto it = traders_.find(uid);
  if (it != traders_.end() && it->second->is_logged_in()) {
    sessions_by_user_[uid].push_back(s);
    s->set_user_id(uid);
    s->set_trader(it->second.get());
    protocol::LoginRspBody rsp;
    rsp.error_id = 0;
    rsp.user_id = uid;
    rsp.trading_day = it->second->user_id();
    protocol::Message msg;
    msg.type = protocol::MsgType::LoginRsp;
    serialize_login_rsp(rsp, msg.body);
    s->send(msg);
    CTP_LOG_INFO("Client re-used login user_id={} peer={}", uid, s->peer_addr());
    return;
  }
  if (it == traders_.end()) {
    auto trader = std::make_unique<CtpTraderAdapter>(
        body.front_trade.empty() ? "tcp://182.254.243.31:40001" : body.front_trade,
        body.broker_id.empty() ? "9999" : body.broker_id,
        body.user_id,
        body.password,
        body.app_id.empty() ? "simnow_client_test" : body.app_id,
        body.auth_code.empty() ? "0000000000000000" : body.auth_code);
    trader->set_login_done_callback([this, uid, s](int err, const std::string& msg) {
      protocol::LoginRspBody rsp;
      rsp.error_id = err;
      rsp.error_msg = msg;
      rsp.user_id = uid;
      auto t = traders_.find(uid);
      if (t != traders_.end()) rsp.trading_day = t->second->user_id();
      protocol::Message m;
      m.type = protocol::MsgType::LoginRsp;
      serialize_login_rsp(rsp, m.body);
      s->send(m);
      CTP_LOG_INFO("Login done user_id={} error_id={}", uid, err);
    });
    trader->set_order_rsp_callback([this, uid](const protocol::OrderRspBody& rsp) {
      auto it = sessions_by_user_.find(uid);
      if (it == sessions_by_user_.end()) return;
      protocol::Message m;
      m.type = protocol::MsgType::OrderRsp;
      serialize_order_rsp(rsp, m.body);
      for (Session* sess : it->second) sess->send(m);
    });
    trader->set_query_rsp_callback([this, uid](const protocol::QueryRspBody& rsp) {
      auto it = sessions_by_user_.find(uid);
      if (it == sessions_by_user_.end()) return;
      protocol::Message m;
      m.type = protocol::MsgType::QueryRsp;
      serialize_query_rsp(rsp, m.body);
      for (Session* sess : it->second) sess->send(m);
    });
    traders_[uid] = std::move(trader);
    it = traders_.find(uid);
  }
  sessions_by_user_[uid].push_back(s);
  s->set_user_id(uid);
  s->set_trader(it->second.get());
  it->second->init();
  ensure_md_connected_and_logged_in(body);
  CTP_LOG_INFO("Login requested user_id={} peer={}", uid, s->peer_addr());
}

void ServerApp::on_order_req(Session* s, const protocol::OrderReqBody& body) {
  std::string uid = body.user_id.empty() ? s->user_id() : body.user_id;
  auto it = traders_.find(uid);
  if (it == traders_.end() || !it->second->is_logged_in()) {
    protocol::OrderRspBody rsp;
    rsp.error_id = -1;
    rsp.error_msg = "not logged in";
    protocol::Message msg;
    msg.type = protocol::MsgType::OrderRsp;
    serialize_order_rsp(rsp, msg.body);
    s->send(msg);
    return;
  }
  it->second->send_order(body, [this, uid](const protocol::OrderRspBody& rsp) {
    auto i = sessions_by_user_.find(uid);
    if (i == sessions_by_user_.end()) return;
    protocol::Message m;
    m.type = protocol::MsgType::OrderRsp;
    serialize_order_rsp(rsp, m.body);
    for (Session* sess : i->second) sess->send(m);
  });
}

void ServerApp::on_cancel_req(Session* s, const protocol::CancelReqBody& body) {
  std::string uid = body.user_id.empty() ? s->user_id() : body.user_id;
  auto it = traders_.find(uid);
  if (it == traders_.end() || !it->second->is_logged_in()) {
    protocol::CancelRspBody rsp;
    rsp.error_id = -1;
    rsp.error_msg = "not logged in";
    protocol::Message msg;
    msg.type = protocol::MsgType::CancelRsp;
    serialize_cancel_rsp(rsp, msg.body);
    s->send(msg);
    return;
  }
  it->second->cancel_order(body, [this, uid](const protocol::CancelRspBody& rsp) {
    auto i = sessions_by_user_.find(uid);
    if (i == sessions_by_user_.end()) return;
    protocol::Message m;
    m.type = protocol::MsgType::CancelRsp;
    serialize_cancel_rsp(rsp, m.body);
    for (Session* sess : i->second) sess->send(m);
  });
}

void ServerApp::on_query_req(Session* s, const protocol::QueryReqBody& body) {
  std::string uid = body.user_id.empty() ? s->user_id() : body.user_id;
  auto it = traders_.find(uid);
  if (it == traders_.end() || !it->second->is_logged_in()) {
    protocol::QueryRspBody rsp;
    rsp.error_id = -1;
    rsp.error_msg = "not logged in";
    protocol::Message msg;
    msg.type = protocol::MsgType::QueryRsp;
    serialize_query_rsp(rsp, msg.body);
    s->send(msg);
    return;
  }
  if (body.query_type == protocol::QueryType::QryTradingAccount)
    it->second->query_account([s](const protocol::QueryRspBody& rsp) {
      protocol::Message m;
      m.type = protocol::MsgType::QueryRsp;
      serialize_query_rsp(rsp, m.body);
      s->send(m);
    });
  else
    it->second->query_position(body.instrument_id, [s](const protocol::QueryRspBody& rsp) {
      protocol::Message m;
      m.type = protocol::MsgType::QueryRsp;
      serialize_query_rsp(rsp, m.body);
      s->send(m);
    });
}

void ServerApp::on_control_req(Session* s, const protocol::ControlReqBody& body) {
  protocol::ControlRspBody rsp;
  rsp.control_type = body.control_type;
  if (body.control_type == protocol::ControlType::DisconnectAccount) {
    auto it = traders_.find(body.user_id);
    if (it != traders_.end()) {
      it->second->shutdown();
      traders_.erase(it);
    }
    sessions_by_user_.erase(body.user_id);
    rsp.error_id = 0;
  } else {
    rsp.error_id = 0;
  }
  protocol::Message msg;
  msg.type = protocol::MsgType::ControlRsp;
  serialize_control_rsp(rsp, msg.body);
  s->send(msg);

  if (body.control_type == protocol::ControlType::ShutdownServer) {
    CTP_LOG_WARN("ShutdownServer requested by peer={}", s->peer_addr());
    // Best-effort resource cleanup then stop accept loop.
    traders_.clear();
    if (md_) md_->shutdown();
    if (server_) server_->stop();
  }
}

void ServerApp::on_sub_md_req(Session* s, const protocol::SubMarketDataReqBody& body) {
  if (!md_) return;
  for (const auto& ins : body.instruments) {
    if (ins.empty()) continue;
    auto& vec = md_subscribers_by_instrument_[ins];
    if (std::find(vec.begin(), vec.end(), s) == vec.end()) vec.push_back(s);
  }
  md_->subscribe(body.instruments);
  CTP_LOG_INFO("SubMarketData instruments={} peer={}", body.instruments.size(), s->peer_addr());
}

void ServerApp::unregister_session(Session* s) {
  std::string uid = s->user_id();
  if (uid.empty()) return;
  auto it = sessions_by_user_.find(uid);
  if (it == sessions_by_user_.end()) return;
  auto& vec = it->second;
  vec.erase(std::remove(vec.begin(), vec.end(), s), vec.end());
  if (vec.empty()) sessions_by_user_.erase(it);
}

}  // namespace server
}  // namespace ctp
