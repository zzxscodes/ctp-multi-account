#include "ctp_multi_account/logging.h"
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <filesystem>

namespace ctp {

namespace {
  std::shared_ptr<spdlog::logger> g_logger;
}

void init_logging(const std::string& log_dir,
                  const std::string& base_name,
                  spdlog::level::level_enum console_level,
                  spdlog::level::level_enum file_level,
                  std::size_t max_file_size,
                  std::size_t max_files) {
  std::filesystem::create_directories(log_dir);
  std::string path = log_dir + "/" + base_name + ".log";

  auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
  console_sink->set_level(console_level);

  auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
      path, max_file_size, max_files);
  file_sink->set_level(file_level);

  g_logger = std::make_shared<spdlog::logger>("ctp_multi",
      spdlog::sinks_init_list{ console_sink, file_sink });
  g_logger->set_level(spdlog::level::trace);
  g_logger->flush_on(spdlog::level::err);
  spdlog::register_logger(g_logger);
}

spdlog::logger* get_logger() {
  return g_logger ? g_logger.get() : spdlog::default_logger().get();
}

}  // namespace ctp
