#include "ctp_multi_account/config.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace ctp {

namespace {

std::string trim(const std::string& s) {
  std::size_t b = 0;
  while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  std::size_t e = s.size();
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}

std::string strip_quotes(const std::string& s) {
  if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') ||
                        (s.front() == '\'' && s.back() == '\''))) {
    return s.substr(1, s.size() - 2);
  }
  return s;
}

bool parse_kv(const std::string& line, std::string& key, std::string& value) {
  auto pos = line.find(':');
  if (pos == std::string::npos) return false;
  key = trim(line.substr(0, pos));
  value = trim(line.substr(pos + 1));
  // Remove inline comment
  auto hash = value.find('#');
  if (hash != std::string::npos) value = trim(value.substr(0, hash));
  value = strip_quotes(value);
  return !key.empty();
}

}  // namespace

std::optional<AppConfig> load_config_yaml(const std::string& path, std::string* err) {
  std::ifstream in(path);
  if (!in.is_open()) {
    if (err) *err = "cannot open config file";
    return std::nullopt;
  }

  AppConfig cfg;
  enum class Section { None, Server, Simnow, Accounts, AccountItem };
  Section sec = Section::None;
  SimNowAccount current_acc;

  std::string raw;
  while (std::getline(in, raw)) {
    std::string line = raw;
    // Remove leading BOM or whitespace
    line = trim(line);
    if (line.empty()) continue;
    if (line[0] == '#') continue;

    // Section headers
    if (line == "server:") {
      sec = Section::Server;
      continue;
    }
    if (line == "simnow:") {
      sec = Section::Simnow;
      continue;
    }
    if (line == "accounts:") {
      sec = Section::Accounts;
      continue;
    }
    if (line[0] == '-' && sec == Section::Accounts) {
      // Start of new account item
      if (!current_acc.user_id.empty()) {
        cfg.simnow.accounts.push_back(current_acc);
        current_acc = SimNowAccount{};
      }
      sec = Section::AccountItem;
      line = trim(line.substr(1));  // remove '-'
      if (line.empty()) continue;
      std::string k, v;
      if (parse_kv(line, k, v)) {
        if (k == "user_id") current_acc.user_id = v;
        else if (k == "password") current_acc.password = v;
      }
      continue;
    }

    std::string key, value;
    if (!parse_kv(line, key, value)) continue;

    switch (sec) {
      case Section::Server:
        if (key == "port") {
          cfg.server.port = static_cast<uint16_t>(std::stoi(value));
        } else if (key == "log_dir") {
          cfg.server.log_dir = value;
        }
        break;
      case Section::Simnow:
        if (key == "broker_id") cfg.simnow.broker_id = value;
        else if (key == "app_id") cfg.simnow.app_id = value;
        else if (key == "auth_code") cfg.simnow.auth_code = value;
        else if (key == "front_trade") cfg.simnow.front_trade = value;
        else if (key == "front_md") cfg.simnow.front_md = value;
        break;
      case Section::AccountItem:
        if (key == "user_id") current_acc.user_id = value;
        else if (key == "password") current_acc.password = value;
        break;
      default:
        break;
    }
  }

  if (!current_acc.user_id.empty()) {
    cfg.simnow.accounts.push_back(current_acc);
  }

  return cfg;
}

}  // namespace ctp


