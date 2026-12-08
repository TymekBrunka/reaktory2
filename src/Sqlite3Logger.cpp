#include <App.hpp>
#include <FileUtils.hpp>
#include <Logging.hpp>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
<<<<<<< HEAD
#include <format>
=======
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db

#include <sqlite3.h>

#ifdef _WIN32
#define SEP "\\"
#else
#define SEP "/"
#endif

Log::write_fun App::log_db_writer =
    [](Log::Logger &logger,
       std::chrono::time_point<std::chrono::system_clock> timestamp,
       uint32_t user_lang, uint8_t tag, Log::translations_key_t message_idx,
<<<<<<< HEAD
       const char *context, bool is_formatted, fmt::format_args *args,
=======
       const char *context, bool is_formatted, std::format_args *args,
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
       void *data) {
      const std::chrono::year_month_day today{
          std::chrono::floor<std::chrono::days>(timestamp)};

      LoggerData *self = (LoggerData *)data;

      if (self->last_day < today) {
        sqlite3_finalize(
            (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement);
        sqlite3_close((sqlite3 *)file_logger_data.sqlite3_conn);

        std::u8string str = FileUtils::APP_ROOT.u8string();
        self->filepath_en =
            std::format("{}" SEP "logs" SEP "{}.sqlite3",
                        std::string(str.begin(), str.end()), today);

        if (sqlite3_open_v2(self->filepath_en.c_str(),
                            (sqlite3 **)&file_logger_data.sqlite3_conn,
                            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL)) {
          std::cerr << "sqlite3 error: "
                    << sqlite3_errmsg((sqlite3 *)file_logger_data.sqlite3_conn)
                    << "\n";
        }

        if (sqlite3_exec(
                (sqlite3 *)file_logger_data.sqlite3_conn,
                "CREATE TABLE IF NOT EXISTS logs (id INTEGER PRIMARY KEY "
                "AUTOINCREMENT, pid INTEGER, thread_id INTEGER, timestamp "
                "REAL, context TEXT, log_level TEXT, message TEXT);",
                NULL, /* Callback function */
                NULL, /* 1st argument to callback */
                NULL  /* Error msg written here */
                )) {
          std::cerr << "sqlite3 error: "
                    << sqlite3_errmsg((sqlite3 *)file_logger_data.sqlite3_conn)
                    << "\n";
        }

        if (sqlite3_prepare_v2(
                (sqlite3 *)file_logger_data.sqlite3_conn,
                "INSERT INTO logs (pid, thread_id, context, log_level, "
                "message) VALUES (?1, ?2, ?3, ?4, ?5);",
                65536, /* Maximum length of zSql in bytes. */
                (sqlite3_stmt **)&file_logger_data
                    .sqlite3_preppared_statement, /* OUT: Statement handle */
                NULL /* OUT: Pointer to unused portion of zSql */
                )) {
          std::cerr << "sqlite3 error: "
                    << sqlite3_errmsg((sqlite3 *)file_logger_data.sqlite3_conn)
                    << "\n";
        }
      }

      const char *log_level = "INFO";
      if (tag & Log::ERROR)
        log_level = "ERROR";
      else if (tag & Log::WARNING)
        log_level = "WARNING";
      else if (tag & Log::VERBOSE)
        log_level = "VERBOSE";
      else if (tag & Log::DEBUG)
        log_level = "DEBUG";

      const char *severity = "LOW";
      if (tag & Log::SEV_HIGH)
        severity = "HIGH";
      else if (tag & Log::SEV_MED)
        severity = "MEDIUM";

      sqlite3_bind_double(
          (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement, 1,
          logger.get_pid());

      sqlite3_bind_double(
          (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement, 2,
          std::hash<std::thread::id>{}(std::this_thread::get_id()));

      std::string msg =
          LOG_FMT(Log::LANG_EN, message_idx, Log::, *args, is_formatted);

      sqlite3_bind_text(
          (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement, 3,
<<<<<<< HEAD
          context, strlen(context), NULL);
=======
          context, sizeof(context) - 1, NULL);
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db

      sqlite3_bind_text(
          (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement, 4,
          log_level, strlen(log_level), NULL);

      sqlite3_bind_text(
          (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement, 5,
          msg.c_str(), msg.size(), NULL);

      if (sqlite3_step(
              (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement)) {
        // std::cerr << "sqlite3 error: "
        //           << sqlite3_errmsg((sqlite3 *)file_logger_data.sqlite3_conn)
        //           << "\n";
      }

      // << std::endl;
    };
