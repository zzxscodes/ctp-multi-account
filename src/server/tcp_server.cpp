#include "ctp_multi_account/tcp_server.h"
#include "ctp_multi_account/session.h"
#include "ctp_multi_account/logging.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <stdexcept>

namespace ctp {
namespace server {

namespace {
  const int kBacklog = 64;
}

TcpServer::TcpServer(uint16_t port, SessionFactory factory)
    : port_(port), factory_(std::move(factory)) {}

TcpServer::~TcpServer() {
  stop();
}

bool TcpServer::start() {
  listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd_ < 0) {
    CTP_LOG_ERROR("socket failed: {}", strerror(errno));
    return false;
  }
  int on = 1;
  setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(port_);
  if (bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    CTP_LOG_ERROR("bind failed: {}", strerror(errno));
    close(listen_fd_);
    listen_fd_ = -1;
    return false;
  }
  if (listen(listen_fd_, kBacklog) < 0) {
    CTP_LOG_ERROR("listen failed: {}", strerror(errno));
    close(listen_fd_);
    listen_fd_ = -1;
    return false;
  }
  running_ = true;
  CTP_LOG_INFO("Server listening on 0.0.0.0:{}", port_);
  return true;
}

void TcpServer::stop() {
  running_ = false;
  if (listen_fd_ >= 0) {
    close(listen_fd_);
    listen_fd_ = -1;
  }
}

void TcpServer::run() {
  while (running_ && listen_fd_ >= 0) {
    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(listen_fd_, &read_fds);
    int max_fd = listen_fd_;
    for (auto& kv : sessions_) {
      int fd = kv.first;
      FD_SET(fd, &read_fds);
      if (fd > max_fd) max_fd = fd;
    }
    struct timeval tv = { 1, 0 };
    int n = select(max_fd + 1, &read_fds, nullptr, nullptr, &tv);
    if (n < 0) {
      if (!running_) break;
      CTP_LOG_WARN("select: {}", strerror(errno));
      continue;
    }
    if (n == 0) continue;
    if (FD_ISSET(listen_fd_, &read_fds)) {
      sockaddr_in peer{};
      socklen_t len = sizeof(peer);
      int fd = accept(listen_fd_, reinterpret_cast<sockaddr*>(&peer), &len);
      if (fd >= 0) {
        int on = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
        auto session = factory_(fd, &peer);
        if (session) {
          sessions_[fd] = std::move(session);
          sessions_[fd]->start();
        } else {
          close(fd);
        }
      }
    }
    std::vector<int> to_remove;
    for (auto& kv : sessions_) {
      int fd = kv.first;
      if (FD_ISSET(fd, &read_fds)) {
        if (!kv.second->read_available())
          to_remove.push_back(fd);
      }
    }
    for (int fd : to_remove) {
      auto it = sessions_.find(fd);
      if (it != sessions_.end()) {
        it->second->close();
        sessions_.erase(it);
      }
    }
  }
  // graceful shutdown: close all sessions after loop ends
  sessions_.clear();
}

void TcpServer::remove_session(int fd) {
  auto it = sessions_.find(fd);
  if (it != sessions_.end())
    sessions_.erase(it);
}

}  // namespace server
}  // namespace ctp
