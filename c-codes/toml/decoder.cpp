#include <nlohmann/json.hpp>

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>

#include "toml.hpp"

using nlohmann::json;

json tagged_value(const std::string &type, const std::string &value) {
  return {{"type", type}, {"value", value}};
}

std::string format_float(const double value) {
  if (std::isnan(value))
    return std::signbit(value) ? "-nan" : "nan";
  if (std::isinf(value))
    return value < 0 ? "-inf" : "inf";

  std::ostringstream output;
  output.imbue(std::locale::classic());
  output << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
  return output.str();
}

// The parser has already validated the date/time syntax.
std::string normalize_datetime(std::string text) {
  const bool has_date = text.size() >= 10 && text[4] == '-' && text[7] == '-';
  if (has_date && text.size() == 10)
    return text;

  const std::size_t seconds_position = has_date ? 16 : 5;
  if (has_date)
    text[10] = 'T';
  if (text.size() == seconds_position || (text.size() > seconds_position && text[seconds_position] != ':'))
    text.insert(seconds_position, ":00");
  if (!text.empty() && text.back() == 'z')
    text.back() = 'Z';
  return text;
}

json to_json(const toml::Value &value) {
  switch (value.type) {
  case toml::ValueType::String:
    return tagged_value("string", value.string);
  case toml::ValueType::Integer:
    return tagged_value("integer", std::to_string(value.integer));
  case toml::ValueType::Float:
    return tagged_value("float", format_float(value.floating));
  case toml::ValueType::Boolean:
    return tagged_value("bool", value.boolean ? "true" : "false");
  case toml::ValueType::OffsetDateTime:
    return tagged_value("datetime", normalize_datetime(value.string));
  case toml::ValueType::LocalDateTime:
    return tagged_value("datetime-local", normalize_datetime(value.string));
  case toml::ValueType::LocalDate:
    return tagged_value("date-local", value.string);
  case toml::ValueType::LocalTime:
    return tagged_value("time-local", normalize_datetime(value.string));
  case toml::ValueType::Array: {
    auto result = json::array();
    for (const auto &element : value.array)
      result.push_back(to_json(element));
    return result;
  }
  case toml::ValueType::Table: {
    auto result = json::object();
    for (const auto &entry : value.table)
      result[entry.first] = to_json(entry.second);
    return result;
  }
  }
  throw std::runtime_error("Unknown value type");
}

int main() {
  try {
    std::ostringstream buffer;
    buffer << std::cin.rdbuf();
    toml::Lexer lexer(buffer.str());
    toml::Parser parser(lexer.tokenize());
    const auto document = parser.parse();
    std::cout << to_json(document).dump(2) << '\n';
    return 0;
  } catch (const std::exception &exception) {
    std::cerr << exception.what() << '\n';
    return 1;
  }
}
