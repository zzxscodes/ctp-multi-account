#include "ctp_multi_account/logging.h"
#include "ctp_multi_account/protocol.h"
#include "ctp_multi_account/config.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int connect_to(const std::string& host, uint16_t port) {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
    close(fd);
    return -1;
  }
  if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    close(fd);
    return -1;
  }
  return fd;
}

bool send_message(int fd, const ctp::protocol::Message& msg) {
  auto raw = msg.encode();
  if (raw.empty()) return false;
  ssize_t n = ::write(fd, raw.data(), raw.size());
  return n == static_cast<ssize_t>(raw.size());
}

bool read_message(int fd, ctp::protocol::Message& msg) {
  char buf[8];
  ssize_t n = ::read(fd, buf, 8);
  if (n != 8) return false;
  uint32_t total = (unsigned char)buf[0] | ((unsigned char)buf[1] << 8) |
                   ((unsigned char)buf[2] << 16) | ((unsigned char)buf[3] << 24);
  if (total < 8 || total > 1024 * 1024) return false;
  std::vector<char> data(total);
  data[0] = buf[0]; data[1] = buf[1]; data[2] = buf[2]; data[3] = buf[3];
  data[4] = buf[4]; data[5] = buf[5]; data[6] = buf[6]; data[7] = buf[7];
  if (total > 8 && ::read(fd, data.data() + 8, total - 8) != static_cast<ssize_t>(total - 8))
    return false;
  return ctp::protocol::Message::decode(data.data(), total, msg);
}

void print_help() {
  std::cout
      << "Commands:\n"
      << "  help\n"
      << "  ping\n"
      << "  login [broker_id user_id password [app_id] [auth_code] [front_trade] [front_md]]\n"
      << "  query_account [user_id]\n"
      << "  query_position <instrument_id> [user_id]\n"
      << "  order <instrument_id> <price> <volume> <B|S> <O|C> [exchange_id] [user_id]\n"
      << "  cancel <order_ref> [order_sys_id] [exchange_id] [instrument_id] [user_id]\n"
      << "  sub_md <instrument_id1, instrument_id2, ...> [user_id]\n"
      << "  disconnect_account <user_id>\n"
      << "  shutdown_server\n"
      << "  exit\n";
}

std::vector<std::string> split_csv(const std::string& s) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (c == ',') {
      if (!cur.empty()) out.push_back(cur);
      cur.clear();
    } else if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
      cur.push_back(c);
    }
  }
  if (!cur.empty()) out.push_back(cur);
  return out;
}

}  // namespace

int main(int argc, char* argv[]) {
  std::string host = "127.0.0.1";
  uint16_t port = 7788;
  std::string log_dir = "logs";
  std::string config_path = "/home/ubuntu/ctp-multi-account/config/example.yaml";
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--server" && i + 1 < argc) {
      std::string s = argv[++i];
      size_t colon = s.find(':');
      if (colon != std::string::npos) {
        host = s.substr(0, colon);
        port = static_cast<uint16_t>(std::atoi(s.c_str() + colon + 1));
      } else {
        host = s;
      }
    } else if (arg == "--port" && i + 1 < argc) {
      port = static_cast<uint16_t>(std::atoi(argv[++i]));
    } else if (arg == "--log-dir" && i + 1 < argc) {
      log_dir = argv[++i];
    } else if (arg == "--config" && i + 1 < argc) {
      config_path = argv[++i];
    }
  }

  std::string cfg_err;
  auto cfg = ctp::load_config_yaml(config_path, &cfg_err);

  ctp::init_logging(log_dir, "ctp_client");
  CTP_LOG_INFO("Connecting to {}:{}", host, port);

  int fd = connect_to(host, port);
  if (fd < 0) {
    CTP_LOG_ERROR("Connect failed");
    return 1;
  }
  CTP_LOG_INFO("Connected");

  std::cout << "Connected. Type 'help' for commands.\n";
  print_help();

  // Default login context loaded from config for passwordless UX
  ctp::protocol::LoginReqBody default_login;
  if (cfg) {
    default_login.broker_id = cfg->simnow.broker_id;
    default_login.app_id = cfg->simnow.app_id;
    default_login.auth_code = cfg->simnow.auth_code;
    default_login.front_trade = cfg->simnow.front_trade;
    default_login.front_md = cfg->simnow.front_md;
    if (!cfg->simnow.accounts.empty()) {
      default_login.user_id = cfg->simnow.accounts[0].user_id;
      default_login.password = cfg->simnow.accounts[0].password;
    }
  }

  std::string line;
  while (true) {
    std::cout << "> " << std::flush;
    if (!std::getline(std::cin, line)) break;
    if (line.empty()) continue;
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;
    if (cmd == "exit" || cmd == "quit") break;
    if (cmd == "help") { print_help(); continue; }

    if (cmd == "ping") {
      ctp::protocol::Message ping;
      ping.type = ctp::protocol::MsgType::Ping;
      if (!send_message(fd, ping)) { std::cout << "send failed\n"; continue; }
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::Pong) std::cout << "pong\n";
      else std::cout << "pong failed\n";
      continue;
    }

    if (cmd == "login") {
      ctp::protocol::LoginReqBody req;
      std::vector<std::string> args;
      {
        std::string token;
        while (iss >> token) args.push_back(token);
      }

      // login         -> use first account in config
      // login 249674  -> use account with user_id=249674 in config
      // login 9999 249674 pwd [app_id] [auth_code] [front_trade] [front_md] -> explicit
      if (args.empty()) {
        req = default_login;
        if (req.user_id.empty() || req.password.empty()) {
          std::cout << "no default account in config; use: login <broker_id> <user_id> <password> ...\n";
          continue;
        }
      } else if (args.size() == 1) {
        // Single user_id: lookup in config accounts
        if (!cfg) {
          std::cout << "no config loaded; use: login <broker_id> <user_id> <password> ...\n";
          continue;
        }
        const std::string uid = args[0];
        const ctp::SimNowAccount* acc = nullptr;
        for (const auto& a : cfg->simnow.accounts) {
          if (a.user_id == uid) { acc = &a; break; }
        }
        if (!acc) {
          std::cout << "account " << uid << " not found in config.simnow.accounts\n";
          continue;
        }
        req = default_login;
        req.user_id = acc->user_id;
        req.password = acc->password;
        if (req.broker_id.empty()) req.broker_id = cfg->simnow.broker_id;
        if (req.app_id.empty()) req.app_id = cfg->simnow.app_id;
        if (req.auth_code.empty()) req.auth_code = cfg->simnow.auth_code;
        if (req.front_trade.empty()) req.front_trade = cfg->simnow.front_trade;
        if (req.front_md.empty()) req.front_md = cfg->simnow.front_md;
      } else {
        // Explicit parameters
        req.broker_id = args[0];
        if (args.size() >= 2) req.user_id = args[1];
        if (args.size() >= 3) req.password = args[2];
        if (req.broker_id.empty() || req.user_id.empty() || req.password.empty()) {
          std::cout << "usage: login [broker_id user_id password [app_id] [auth_code] [front_trade] [front_md]]\n";
          continue;
        }
        if (args.size() >= 4) req.app_id = args[3];
        if (args.size() >= 5) req.auth_code = args[4];
        if (args.size() >= 6) req.front_trade = args[5];
        if (args.size() >= 7) req.front_md = args[6];

        if (req.app_id.empty()) req.app_id = default_login.app_id.empty() ? "simnow_client_test" : default_login.app_id;
        if (req.auth_code.empty()) req.auth_code = default_login.auth_code.empty() ? "0000000000000000" : default_login.auth_code;
        if (req.front_trade.empty()) req.front_trade = default_login.front_trade.empty() ? "tcp://182.254.243.31:40001" : default_login.front_trade;
        if (req.front_md.empty()) req.front_md = default_login.front_md.empty() ? "tcp://182.254.243.31:40011" : default_login.front_md;
      }

      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::LoginReq;
      ctp::protocol::serialize_login_req(req, msg.body);
      if (!send_message(fd, msg)) { std::cout << "send failed\n"; continue; }
      ctp::protocol::Message rsp;
      if (!read_message(fd, rsp) || rsp.type != ctp::protocol::MsgType::LoginRsp) {
        std::cout << "login rsp failed\n"; continue;
      }
      ctp::protocol::LoginRspBody body;
      if (ctp::protocol::deserialize_login_rsp(rsp.body.data(), rsp.body.size(), body)) {
        std::cout << "login: error_id=" << body.error_id << " msg=" << body.error_msg << " user_id=" << body.user_id << "\n";
      }
      continue;
    }

    if (cmd == "query_account") {
      ctp::protocol::QueryReqBody req;
      iss >> req.user_id;
      if (req.user_id.empty()) req.user_id = default_login.user_id;
      req.query_type = ctp::protocol::QueryType::QryTradingAccount;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::QueryReq;
      ctp::protocol::serialize_query_req(req, msg.body);
      send_message(fd, msg);
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::QueryRsp) {
        ctp::protocol::QueryRspBody body;
        if (ctp::protocol::deserialize_query_rsp(rsp.body.data(), rsp.body.size(), body))
          std::cout << "query_account: error_id=" << body.error_id << " msg=" << body.error_msg << " payload=" << body.payload << "\n";
      }
      continue;
    }

    if (cmd == "query_position") {
      ctp::protocol::QueryReqBody req;
      iss >> req.instrument_id >> req.user_id;
      if (req.instrument_id.empty()) {
        std::cout << "usage: query_position <instrument_id> [user_id]\n";
        continue;
      }
      if (req.user_id.empty()) req.user_id = default_login.user_id;
      req.query_type = ctp::protocol::QueryType::QryInvestorPosition;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::QueryReq;
      ctp::protocol::serialize_query_req(req, msg.body);
      send_message(fd, msg);
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::QueryRsp) {
        ctp::protocol::QueryRspBody body;
        if (ctp::protocol::deserialize_query_rsp(rsp.body.data(), rsp.body.size(), body))
          std::cout << "query_position: error_id=" << body.error_id << " msg=" << body.error_msg << " payload=" << body.payload << "\n";
      }
      continue;
    }

    if (cmd == "sub_md") {
      std::string csv;
      ctp::protocol::SubMarketDataReqBody req;
      iss >> csv >> req.user_id;
      if (csv.empty()) {
        std::cout << "usage: sub_md <instrument_id1,instrument_id2,...> [user_id]\n";
        continue;
      }
      req.instruments = split_csv(csv);
      if (req.user_id.empty()) req.user_id = default_login.user_id;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::SubMarketData;
      ctp::protocol::serialize_sub_md_req(req, msg.body);
      send_message(fd, msg);
      std::cout << "subscribed\n";

      // Read a few market data messages non-blocking-ish (simple demo: try 5 reads)
      for (int i = 0; i < 5; ++i) {
        ctp::protocol::Message rsp;
        if (!read_message(fd, rsp)) break;
        if (rsp.type == ctp::protocol::MsgType::MarketData) {
          ctp::protocol::MarketDataBody md;
          if (ctp::protocol::deserialize_market_data(rsp.body.data(), rsp.body.size(), md)) {
            std::cout << "md " << md.instrument_id << " last=" << md.last_price
                      << " bid=" << md.bid_price1 << "@" << md.bid_volume1
                      << " ask=" << md.ask_price1 << "@" << md.ask_volume1
                      << " t=" << md.update_time << "." << md.update_millisec << "\n";
          }
        } else {
          // put back/ignore for demo
        }
      }
      continue;
    }

    if (cmd == "order") {
      std::string instrument, side, oc, ex, uid;
      double price = 0;
      int vol = 0;
      iss >> instrument >> price >> vol >> side >> oc >> ex >> uid;
      if (instrument.empty() || vol <= 0 || (side != "B" && side != "S") || (oc != "O" && oc != "C")) {
        std::cout << "usage: order <instrument_id> <price> <volume> <B|S> <O|C> [exchange_id] [user_id]\n";
        continue;
      }
      ctp::protocol::OrderReqBody req;
      req.instrument_id = instrument;
      req.price = price;
      req.volume = vol;
      req.direction = (side == "B") ? '0' : '1';
      req.offset_flag = (oc == "C") ? '1' : '0';
      req.exchange_id = ex;
      req.user_id = uid;
      if (req.user_id.empty()) req.user_id = default_login.user_id;

      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::OrderReq;
      ctp::protocol::serialize_order_req(req, msg.body);
      send_message(fd, msg);

      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::OrderRsp) {
        ctp::protocol::OrderRspBody body;
        if (ctp::protocol::deserialize_order_rsp(rsp.body.data(), rsp.body.size(), body)) {
          std::cout << "order_rsp: error_id=" << body.error_id << " msg=" << body.error_msg
                    << " order_ref=" << body.order_ref << " order_sys_id=" << body.order_sys_id
                    << " status=" << body.order_status << "\n";
        }
      }
      continue;
    }

    if (cmd == "cancel") {
      ctp::protocol::CancelReqBody req;
      iss >> req.order_ref >> req.order_sys_id >> req.exchange_id >> req.instrument_id >> req.user_id;
      if (req.order_ref.empty() && req.order_sys_id.empty()) {
        std::cout << "usage: cancel <order_ref> [order_sys_id] [exchange_id] [instrument_id] [user_id]\n";
        continue;
      }
      if (req.user_id.empty()) req.user_id = default_login.user_id;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::CancelReq;
      ctp::protocol::serialize_cancel_req(req, msg.body);
      send_message(fd, msg);
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::CancelRsp) {
        ctp::protocol::CancelRspBody body;
        if (ctp::protocol::deserialize_cancel_rsp(rsp.body.data(), rsp.body.size(), body)) {
          std::cout << "cancel_rsp: error_id=" << body.error_id << " msg=" << body.error_msg
                    << " order_ref=" << body.order_ref << " order_sys_id=" << body.order_sys_id << "\n";
        }
      }
      continue;
    }

    if (cmd == "disconnect_account") {
      ctp::protocol::ControlReqBody req;
      iss >> req.user_id;
      if (req.user_id.empty()) {
        std::cout << "usage: disconnect_account <user_id>\n";
        continue;
      }
      req.control_type = ctp::protocol::ControlType::DisconnectAccount;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::ControlReq;
      ctp::protocol::serialize_control_req(req, msg.body);
      send_message(fd, msg);
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::ControlRsp) {
        ctp::protocol::ControlRspBody body;
        if (ctp::protocol::deserialize_control_rsp(rsp.body.data(), rsp.body.size(), body))
          std::cout << "control: error_id=" << body.error_id << " msg=" << body.error_msg << "\n";
      }
      continue;
    }

    if (cmd == "shutdown_server") {
      ctp::protocol::ControlReqBody req;
      req.control_type = ctp::protocol::ControlType::ShutdownServer;
      ctp::protocol::Message msg;
      msg.type = ctp::protocol::MsgType::ControlReq;
      ctp::protocol::serialize_control_req(req, msg.body);
      send_message(fd, msg);
      ctp::protocol::Message rsp;
      if (read_message(fd, rsp) && rsp.type == ctp::protocol::MsgType::ControlRsp) {
        ctp::protocol::ControlRspBody body;
        if (ctp::protocol::deserialize_control_rsp(rsp.body.data(), rsp.body.size(), body))
          std::cout << "shutdown_server: error_id=" << body.error_id << " msg=" << body.error_msg << "\n";
      }
      continue;
    }

    std::cout << "unknown command\n";
  }

  CTP_LOG_INFO("Client exit. Close connection.");
  close(fd);
  return 0;
}
