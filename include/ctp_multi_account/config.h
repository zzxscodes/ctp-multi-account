#ifndef CTP_MULTI_ACCOUNT_CONFIG_H
#define CTP_MULTI_ACCOUNT_CONFIG_H

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ctp {

struct SimNowAccount {
  std::string user_id;
  std::string password;
};

struct SimNowConfig {
  std::string broker_id{"9999"};
  std::string app_id{"simnow_client_test"};
  std::string auth_code{"0000000000000000"};
  std::string front_trade{"tcp://182.254.243.31:40001"};
  std::string front_md{"tcp://182.254.243.31:40011"};
  std::vector<SimNowAccount> accounts;
};

struct ServerConfig {
  uint16_t port{7788};
  std::string log_dir{"logs"};
};

struct AppConfig {
  ServerConfig server;
  SimNowConfig simnow;
};

// Load YAML from file path. Returns std::nullopt on failure.
std::optional<AppConfig> load_config_yaml(const std::string& path, std::string* err = nullptr);

}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_CONFIG_H

