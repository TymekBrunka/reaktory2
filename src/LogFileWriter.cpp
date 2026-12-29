#include <App.hpp>
#include <FileUtils.hpp>
#include <Logging.hpp>
#include <chrono>
#include <fmt/base.h>
#include <fmt/chrono.h>
#include <format>
#include <sstream>
#include <thread>

#ifdef _WIN32
#define SEP "\\"
#else
#define SEP "/"
#endif

inline void App::consume_logs() {
  std::stringstream ss;
  std::stringstream ss_en;
  for (const auto &log : file_logger_data.leftover_logs) {
    const std::chrono::year_month_day today{
        std::chrono::floor<std::chrono::days>(
            std::chrono::system_clock::now())};

    if (file_logger_data.last_day < today) {
      file_logger_data.file.close();
      file_logger_data.file_en.close();
      file_logger_data.filepath = std::format(
          "{}" SEP "logs" SEP "{}.log", FileUtils::APP_ROOT.string(), today);
      file_logger_data.filepath_en = std::format(
          "{}" SEP "logs" SEP "{}.en.log", FileUtils::APP_ROOT.string(), today);
      file_logger_data.file.open(file_logger_data.filepath, std::ios_base::app);
      file_logger_data.file_en.open(file_logger_data.filepath_en,
                                    std::ios_base::app);
    }

    const char *log_level = "INFO";
    if (log.tag & Log::ERROR)
      log_level = "ERROR";
    else if (log.tag & Log::WARNING)
      log_level = "WARNING";
    else if (log.tag & Log::VERBOSE)
      log_level = "VERBOSE";
    else if (log.tag & Log::DEBUG)
      log_level = "DEBUG";

    const char *severity = "LOW";
    if (log.tag & Log::SEV_HIGH)
      severity = "HIGH";
    else if (log.tag & Log::SEV_MED)
      severity = "MEDIUM";

    ss << fmt::format(
        "[pid: {}][tid: {}][{}][{}][{}][{}] {}\n", logger.get_pid(),
        std::hash<std::thread::id>{}(std::this_thread::get_id()), log.timestamp,
        log.context, log_level, severity, log.message);

    ss_en << fmt::format(
        "[pid: {}][tid: {}][{}][{}][{}][{}] {}\n", logger.get_pid(),
        std::hash<std::thread::id>{}(std::this_thread::get_id()), log.timestamp,
        log.context, log_level, severity, log.message_en);
  }
  file_logger_data.file << ss.str();
  file_logger_data.file_en << ss_en.str();
  file_logger_data.leftover_logs.clear();

  if (file_logger_data.logs.size() > 512) {
    file_logger_data.logs.erase(file_logger_data.logs.begin(),
                                file_logger_data.logs.end() - 513);
  }
}
