/* Copyright (c) 2024 Otto Link. Distributed under the terms of the GNU General
 * Public License. The full license is in the file LICENSE, distributed with
 * this software. */

/**
 * @file logger.hpp
 * @author Otto Link (otto.link.bv@gmail.com)
 * @brief Defines the `Logger` class, which forwards the library log messages to
 * a callback provided by the host application.
 *
 * The library has no logging backend of its own. An application (e.g. a game
 * engine) installs a plain function pointer with `Logger::set_callback` and
 * receives every message, already formatted, along with its level. A default
 * callback writing to the standard error stream is installed at startup.
 *
 * @copyright Copyright (c) 2024 Otto Link. Distributed under the terms of the
 * GNU General Public License. See the file LICENSE for the full license.
 */
#pragma once

#include <format>
#include <string>
#include <utility>

namespace gngui
{

enum class LogLevel
{
  trace,
  debug,
  info,
  warn,
  error,
  critical
};

/**
 * @brief Signature of the logging function implemented by the application.
 *
 * The message is only valid for the duration of the call.
 */
using LogCallback = void (*)(LogLevel level, const std::string &message);

/**
 * @class Logger
 * @brief Formats the library log messages and hands them to the log callback.
 */
class Logger
{
public:
  /**
   * @brief Retrieves the logger instance, e.g. `Logger::log()->info("id: {}", id)`.
   */
  static Logger *log();

  /**
   * @brief Installs the function receiving the log messages.
   * @param new_callback The logging function, or `nullptr` to disable logging.
   *
   * Not synchronized: install the callback before using the library from
   * several threads.
   */
  static void set_callback(LogCallback new_callback);

  static LogCallback get_callback();

  /**
   * @brief The callback installed at startup: writes to the standard error stream.
   */
  static void default_callback(LogLevel level, const std::string &message);

  template <typename... Args>
  void trace(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::trace, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  void debug(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::debug, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  void info(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::info, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  void warn(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::warn, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  void error(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::error, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  void critical(std::format_string<Args...> fmt, Args &&...args) const
  {
    this->write(LogLevel::critical, fmt, std::forward<Args>(args)...);
  }

private:
  Logger() = default;
  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;

  template <typename... Args>
  void write(LogLevel level, std::format_string<Args...> fmt, Args &&...args) const
  {
    // nothing is formatted when logging is disabled
    if (callback)
      callback(level, std::format(fmt, std::forward<Args>(args)...));
  }

  static LogCallback callback;
};

} // namespace gngui
