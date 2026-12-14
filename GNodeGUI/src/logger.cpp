/* Copyright (c) 2024 Otto Link. Distributed under the terms of the GNU General
 * Public License. The full license is in the file LICENSE, distributed with
 * this software. */
#include <iostream>

#include "gnodegui/logger.hpp"

namespace gngui
{

LogCallback Logger::callback = &Logger::default_callback;

void Logger::default_callback(LogLevel level, const std::string &message)
{
  static const char *const labels[] = {"T", "D", "I", "W", "E", "C"};
  std::clog << "[gngui] [" << labels[static_cast<int>(level)] << "] " << message
            << std::endl;
}

LogCallback Logger::get_callback() { return callback; }

Logger *Logger::log()
{
  static Logger instance;
  return &instance;
}

void Logger::set_callback(LogCallback new_callback) { callback = new_callback; }

} // namespace gngui
