#pragma once
#include <Translations.hpp>
#include <core.hpp>
#include <cstdint>
#include <fmt/base.h>
#include <fmt/chrono.h>
#include <string_view>

#ifdef NDEBUG
#include <TranslationMessages.h>
#endif

namespace Log {

enum LOG_LANG {
  LANG_PL,
  LANG_EN,
};

extern translations_map_t messages[];

// using string = std::basic_string<char, std::char_traits<char>,
//                                  Allocators::RPmallocator<char>>;

enum LOG_TAG {
  INFO = 1u << 0,
  DEBUG = 1u << 1,
  VERBOSE = 1u << 2,
  WARNING = 1u << 3,
  ERROR = 1u << 4,

  SEV_LOW = 1u << 5,
  SEV_MED = 1u << 6,
  SEV_HIGH = 1u << 7,

  DEFAULT = INFO,
  ACCEPT_DEFAULTS = 255u & ~VERBOSE,
  ACCEPT_ALL = 255u,
};

// struct Message {
//   LOG_TAG tag;
//   uintptr_t additional_data;
//   const char *context;
//   std::string message;
// };
class Logger;

typedef void (*write_fun)(
    Logger &logger,
    std::chrono::time_point<std::chrono::system_clock> timestamp,
    uint32_t user_lang, uint8_t tag, translations_key_t message_idx,
    const char *context, bool is_formatted, fmt::format_args *args, void *data);

struct Callback {
  uint8_t tag = DEFAULT;
  void *data;
  write_fun write;
};

class Logger {
private:
  uint32_t user_lang = 0;
  int32_t pid = 0;
  std::vector<Callback> callbacks;

public:
  Logger() = default;
  ~Logger() = default;

  static Logger *Global;

  inline int32_t get_pid() const { return pid; }

  Logger(uint32_t user_lang_, const std::vector<Callback> &callbacks_);

  Logger(uint32_t user_lang_, std::vector<Callback> &&callbacks_);

  void log(uint8_t tag, uintptr_t additional_data, const char *context,
           translations_key_t message_idx, fmt::format_args &&args);

  void log_uform(uint8_t tag, uintptr_t additional_data, const char *context,
                 translations_key_t message_idx);
};

inline void log(uint8_t tag, uintptr_t additional_data, const char *context,
                translations_key_t message_idx, fmt::format_args &&args) {

  Logger::Global->log(tag, additional_data, context, message_idx,
                      std::move(args));
}

inline void log_uform(uint8_t tag, uintptr_t additional_data,
                      const char *context, translations_key_t message_idx) {

  Logger::Global->log_uform(tag, additional_data, context, message_idx);
}

// #define LOG_MSG(lang, idx, namespac) \
//   namespac messages[namespac id] ...

#define LOG_FMT(lang, idx, namespac, args, do_fmt)                             \
<<<<<<< HEAD
  ((do_fmt) ? fmt::vformat(namespac messages[lang][idx], (args))               \
=======
  ((do_fmt) ? std::vformat(namespac messages[lang][idx].data(), (args))               \
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
            : namespac messages[lang][idx]).data()

extern Callback ConsoleLog_Callback;

} // namespace Log
