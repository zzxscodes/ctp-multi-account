#include "ctp_multi_account/session.h"
#include "ctp_multi_account/tcp_server.h"
#include "ctp_multi_account/server_app.h"
#include "ctp_multi_account/logging.h"
#include "ctp_multi_account/protocol.h"
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>

namespace ctp {
namespace server {

Session::Session(int fd, TcpServer* server, ServerApp* app)
    : fd_(fd), server_(server), app_(app) {
  sockaddr_in addr{};
  socklen_t len = sizeof(addr);
  if (getpeername(fd, reinterpret_cast<sockaddr*>(&addr), &len) == 0) {
    char buf[64];
    inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof(buf));
    peer_addr_ = buf;
    peer_addr_ += ":";
    peer_addr_ += std::to_string(ntohs(addr.sin_port));
  } else {
    peer_addr_ = "unknown";
  }
}

Session::~Session() {
  close();
}

void Session::start() {
  CTP_LOG_INFO("Session started fd={} peer={}", fd_, peer_addr_);
}

void Session::send(const protocol::Message& msg) {
  auto raw = msg.encode();
  if (raw.empty()) return;
  send_raw(raw.data(), static_cast<uint32_t>(raw.size()));
}

void Session::send_raw(const void* data, uint32_t len) {
  write_queue_.emplace_back(static_cast<const char*>(data), static_cast<const char*>(data) + len);
  // In a full impl we would use select/poll and write when socket writable
  ssize_t n = ::write(fd_, data, len);
  if (n == static_cast<ssize_t>(len)) {
    write_queue_.pop_back();
    return;
  }
  if (n > 0) {
    write_queue_.back().erase(write_queue_.back().begin(), write_queue_.back().begin() + n);
  }
}

void Session::close() {
  int f = fd_;
  fd_ = -1;
  if (f >= 0) {
    if (app_) app_->unregister_session(this);
    ::close(f);
  }
}

bool Session::read_available() {
  char buf[4096];
  ssize_t n = ::read(fd_, buf, sizeof(buf));
  if (n <= 0) return false;
  read_buf_.insert(read_buf_.end(), buf, buf + n);
  while (read_one_message()) {}
  return true;
}

bool Session::read_one_message() {
  if (read_buf_.size() < protocol::kHeaderSize) return false;
  uint32_t total = 0;
  total = static_cast<unsigned char>(read_buf_[0]) |
         (static_cast<unsigned char>(read_buf_[1]) << 8) |
         (static_cast<unsigned char>(read_buf_[2]) << 16) |
         (static_cast<unsigned char>(read_buf_[3]) << 24);
  if (total < protocol::kHeaderSize || total > protocol::kMaxBodySize + protocol::kHeaderSize) {
    CTP_LOG_WARN("Invalid message length {}", total);
    read_buf_.clear();
    return false;
  }
  if (read_buf_.size() < total) return false;
  protocol::Message msg;
  if (!protocol::Message::decode(read_buf_.data(), total, msg)) {
    read_buf_.erase(read_buf_.begin(), read_buf_.begin() + total);
    return true;
  }
  read_buf_.erase(read_buf_.begin(), read_buf_.begin() + total);
  dispatch(msg);
  return true;
}

void Session::dispatch(const protocol::Message& msg) {
  switch (msg.type) {
    case protocol::MsgType::Ping: {
      protocol::Message pong;
      pong.type = protocol::MsgType::Pong;
      send(pong);
      break;
    }
    case protocol::MsgType::LoginReq: {
      protocol::LoginReqBody body;
      if (ctp::protocol::deserialize_login_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_login_req(this, body);
      break;
    }
    case protocol::MsgType::OrderReq: {
      protocol::OrderReqBody body;
      if (ctp::protocol::deserialize_order_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_order_req(this, body);
      break;
    }
    case protocol::MsgType::CancelReq: {
      protocol::CancelReqBody body;
      if (ctp::protocol::deserialize_cancel_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_cancel_req(this, body);
      break;
    }
    case protocol::MsgType::QueryReq: {
      protocol::QueryReqBody body;
      if (ctp::protocol::deserialize_query_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_query_req(this, body);
      break;
    }
    case protocol::MsgType::ControlReq: {
      protocol::ControlReqBody body;
      if (ctp::protocol::deserialize_control_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_control_req(this, body);
      break;
    }
    case protocol::MsgType::SubMarketData: {
      protocol::SubMarketDataReqBody body;
      if (ctp::protocol::deserialize_sub_md_req(msg.body.data(), msg.body.size(), body) && app_)
        app_->on_sub_md_req(this, body);
      break;
    }
    default:
      CTP_LOG_DEBUG("Unhandled msg type {}", static_cast<int>(msg.type));
  }
}

}  // namespace server
}  // namespace ctp
