#include "ctp_multi_account/logging.h"
#include "ctp_multi_account/server_app.h"
#include "ctp_multi_account/config.h"
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
  uint16_t port = 7788;
  std::string log_dir = "logs";
  std::string config_path = "/home/ubuntu/ctp-multi-account/config/example.yaml";
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--port" && i + 1 < argc) {
      port = static_cast<uint16_t>(std::atoi(argv[++i]));
    } else if (arg == "--log-dir" && i + 1 < argc) {
      log_dir = argv[++i];
    } else if (arg == "--config" && i + 1 < argc) {
      config_path = argv[++i];
    }
  }

  // Load config (optional override by CLI flags)
  std::string cfg_err;
  auto cfg = ctp::load_config_yaml(config_path, &cfg_err);
  if (cfg) {
    port = cfg->server.port;
    log_dir = cfg->server.log_dir;
  }

  ctp::init_logging(log_dir, "ctp_server");
  CTP_LOG_INFO("CTP Multi-Account Server starting on port {}", port);

  ctp::server::ServerApp app(port, cfg ? cfg->simnow.front_md : "tcp://182.254.243.31:40011");
  if (!app.start()) {
    CTP_LOG_ERROR("Server start failed");
    return 1;
  }
  app.run();
  CTP_LOG_INFO("Server stopped");
  return 0;
}
