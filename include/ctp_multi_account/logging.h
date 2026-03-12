#ifndef CTP_MULTI_ACCOUNT_LOGGING_H
#define CTP_MULTI_ACCOUNT_LOGGING_H

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <memory>
#include <string>

namespace ctp {

void init_logging(const std::string& log_dir = "logs",
                  const std::string& base_name = "ctp_multi",
                  spdlog::level::level_enum console_level = spdlog::level::info,
                  spdlog::level::level_enum file_level = spdlog::level::trace,
                  std::size_t max_file_size = 5 * 1024 * 1024,
                  std::size_t max_files = 5);

spdlog::logger* get_logger();

}  // namespace ctp

#define CTP_LOG_TRACE(...)    SPDLOG_LOGGER_TRACE(ctp::get_logger(), __VA_ARGS__)
#define CTP_LOG_DEBUG(...)    SPDLOG_LOGGER_DEBUG(ctp::get_logger(), __VA_ARGS__)
#define CTP_LOG_INFO(...)     SPDLOG_LOGGER_INFO(ctp::get_logger(), __VA_ARGS__)
#define CTP_LOG_WARN(...)     SPDLOG_LOGGER_WARN(ctp::get_logger(), __VA_ARGS__)
#define CTP_LOG_ERROR(...)    SPDLOG_LOGGER_ERROR(ctp::get_logger(), __VA_ARGS__)
#define CTP_LOG_CRITICAL(...) SPDLOG_LOGGER_CRITICAL(ctp::get_logger(), __VA_ARGS__)

#endif  // CTP_MULTI_ACCOUNT_LOGGING_H
