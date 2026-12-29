#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace toml {

enum class TokenType {
  End,
  Whitespace,
  Newline,
  Comment,
  Bare,

  BasicString,
  LiteralString,
  MultilineBasicString,
  MultilineLiteralString,

  Equal,
  Dot,
  Comma,
  LeftBracket,
  RightBracket,
  LeftBrace,
  RightBrace
};
inline const char *to_string(TokenType type) {
  switch (type) {
  case TokenType::End:
    return "End";
  case TokenType::Whitespace:
    return "Whitespace";
  case TokenType::Newline:
    return "Newline";
  case TokenType::Comment:
    return "Comment";
  case TokenType::Bare:
    return "Bare";
  case TokenType::BasicString:
    return "BasicString";
  case TokenType::LiteralString:
    return "LiteralString";
  case TokenType::MultilineBasicString:
    return "MultilineBasicString";
  case TokenType::MultilineLiteralString:
    return "MultilineLiteralString";
  case TokenType::Equal:
    return "Equal";
  case TokenType::Dot:
    return "Dot";
  case TokenType::Comma:
    return "Comma";
  case TokenType::LeftBracket:
    return "LeftBracket";
  case TokenType::RightBracket:
    return "RightBracket";
  case TokenType::LeftBrace:
    return "LeftBrace";
  case TokenType::RightBrace:
    return "RightBrace";
  }
  return "Unknown";
}
struct Token {
  TokenType type;
  std::string text;
  std::size_t line;
  std::size_t column;
};
inline std::ostream &operator<<(std::ostream &output, TokenType type) {
  return output << to_string(type);
}

inline std::ostream &operator<<(std::ostream &output, const Token &token) {
  return output << "Token { type: " << token.type << ", text: \"" << token.text << "\", line: " << token.line
                << ", column: " << token.column << " }";
}
namespace details {
inline bool is_whitespace(char character) {
  return character == ' ' || character == '\t';
}

inline bool is_newline(char character) {
  return character == '\r' || character == '\n';
}

inline bool is_digit(char character) {
  return character >= '0' && character <= '9';
}

inline bool is_control(char character) {
  const auto byte = static_cast<unsigned char>(character);
  return byte < 32 || byte == 127;
}

inline int hex_digit(char character) {
  if (is_digit(character))
    return character - '0';
  if (character >= 'a' && character <= 'f')
    return character - 'a' + 10;
  if (character >= 'A' && character <= 'F')
    return character - 'A' + 10;
  return -1;
}
} // namespace details
namespace utf8 {
inline void validate(const std::string &text) {
  for (std::size_t position = 0; position < text.size();) {
    unsigned byte = static_cast<unsigned char>(text[position++]);
    if (byte < 128)
      continue;
    unsigned remaining = 0, code_point = 0, minimum = 0;
    if (byte >= 0xC2 && byte <= 0xDF) {
      remaining = 1;
      code_point = byte & 31;
      minimum = 128;
    } else if (byte >= 0xE0 && byte <= 0xEF) {
      remaining = 2;
      code_point = byte & 15;
      minimum = 2048;
    } else if (byte >= 0xF0 && byte <= 0xF4) {
      remaining = 3;
      code_point = byte & 7;
      minimum = 65536;
    } else
      throw std::runtime_error("Invalid UTF-8");
    while (remaining--) {
      if (position == text.size())
        throw std::runtime_error("Truncated UTF-8");
      byte = static_cast<unsigned char>(text[position++]);
      if ((byte & 192) != 128)
        throw std::runtime_error("Invalid UTF-8");
      code_point = (code_point << 6) | (byte & 63);
    }
    if (code_point < minimum || code_point > 0x10FFFF || (code_point >= 0xD800 && code_point <= 0xDFFF))
      throw std::runtime_error("Invalid UTF-8 code point");
  }
}

inline std::string encode(std::uint32_t code_point) {
  if (code_point > 0x10FFFF || (code_point >= 0xD800 && code_point <= 0xDFFF))
    throw std::runtime_error("Invalid Unicode scalar");
  std::string result;
  if (code_point < 128)
    result += static_cast<char>(code_point);
  else if (code_point < 2048) {
    result += static_cast<char>(192 | (code_point >> 6));
    result += static_cast<char>(128 | (code_point & 63));
  } else if (code_point < 65536) {
    result += static_cast<char>(224 | (code_point >> 12));
    result += static_cast<char>(128 | ((code_point >> 6) & 63));
    result += static_cast<char>(128 | (code_point & 63));
  } else {
    result += static_cast<char>(240 | (code_point >> 18));
    result += static_cast<char>(128 | ((code_point >> 12) & 63));
    result += static_cast<char>(128 | ((code_point >> 6) & 63));
    result += static_cast<char>(128 | (code_point & 63));
  }
  return result;
}
} // namespace utf8
class Lexer {
private:
  std::string source_;
  std::size_t position_ = 0;
  std::size_t line_ = 1;
  std::size_t column_ = 1;
  char peek(std::size_t offset = 0) const {
    return offset < source_.size() - position_ ? source_[position_ + offset] : '\0';
  }

  [[noreturn]] void fail(const std::string &message) const {
    throw std::runtime_error(std::to_string(line_) + ":" + std::to_string(column_) + ": " + message);
  }

  char advance() {
    if (eof())
      fail("Unexpected end");
    const char character = source_[position_++];
    if (character == '\n') {
      ++line_;
      column_ = 1;
    } else
      ++column_;
    return character;
  }

  Token single(TokenType type) {
    Token token{type, "", line_, column_};
    token.text += advance();
    return token;
  }

  static bool delimiter(char character) {
    return details::is_whitespace(character) || details::is_newline(character) || character == '#' ||
           character == '"' || character == '\'' || character == '=' || character == '.' || character == ',' ||
           character == '[' || character == ']' || character == '{' || character == '}';
  }

  Token read_whitespace() {
    Token token{TokenType::Whitespace, "", line_, column_};
    while (details::is_whitespace(peek()))
      token.text += advance();
    return token;
  }

  Token read_newline() {
    Token token{TokenType::Newline, "", line_, column_};
    if (peek() == '\r') {
      if (peek(1) != '\n')
        fail("Invalid line ending");
      token.text += advance();
    }
    token.text += advance();
    return token;
  }

  Token read_comment() {
    Token token{TokenType::Comment, "", line_, column_};
    while (!eof() && !details::is_newline(peek())) {
      if (details::is_control(peek()) && peek() != '\t')
        fail("Invalid comment");
      token.text += advance();
    }
    return token;
  }

  Token read_bare() {
    Token token{TokenType::Bare, "", line_, column_};
    while (!eof() && !delimiter(peek())) {
      if (details::is_control(peek()))
        fail("Invalid control character");
      token.text += advance();
    }
    return token;
  }

  Token read_string() {
    const char quote = peek();
    const bool basic = quote == '"';
    const bool multiline = peek(1) == quote && peek(2) == quote;
    const auto type = multiline ? (basic ? TokenType::MultilineBasicString : TokenType::MultilineLiteralString)
                                : (basic ? TokenType::BasicString : TokenType::LiteralString);
    Token token{type, "", line_, column_};
    const int delimiter = multiline ? 3 : 1;
    for (int index = 0; index < delimiter; ++index)
      token.text += advance();
    while (!eof()) {
      const char character = peek();
      if (character == quote) {
        int count = 0;
        do {
          token.text += advance();
          ++count;
        } while (multiline && peek() == quote);
        if (count > 5)
          fail("Too many quotes");
        if (!multiline || count >= 3)
          return token;
        continue;
      }
      if (basic && character == '\\') {
        token.text += advance();
        if (eof())
          fail("Incomplete escape");
        if (!details::is_whitespace(peek()) && !details::is_newline(peek())) {
          if (details::is_control(peek()))
            fail("Invalid escape");
          token.text += advance();
        }
        continue;
      }
      if (details::is_newline(character)) {
        if (!multiline)
          fail("Newline in string");
        if (character == '\r' && peek(1) != '\n')
          fail("Invalid line ending");
      } else if (details::is_control(character) && character != '\t')
        fail("Invalid string character");
      token.text += advance();
    }
    fail("Unterminated string");
  }

public:
  explicit Lexer(const std::string &source) : source_(source) { utf8::validate(source_); }

  bool eof() const { return position_ == source_.size(); }

  Token next() {
    if (eof())
      return {TokenType::End, "", line_, column_};
    switch (peek()) {
    case ' ':
    case '\t':
      return read_whitespace();
    case '\r':
    case '\n':
      return read_newline();
    case '#':
      return read_comment();
    case '"':
    case '\'':
      return read_string();
    case '=':
      return single(TokenType::Equal);
    case '.':
      return single(TokenType::Dot);
    case ',':
      return single(TokenType::Comma);
    case '[':
      return single(TokenType::LeftBracket);
    case ']':
      return single(TokenType::RightBracket);
    case '{':
      return single(TokenType::LeftBrace);
    case '}':
      return single(TokenType::RightBrace);
    default:
      return read_bare();
    }
  }

  std::vector<Token> tokenize() {
    std::vector<Token> tokens;
    do {
      tokens.push_back(next());
    } while (tokens.back().type != TokenType::End);
    return tokens;
  }
};
class TokenStream {
private:
  std::vector<Token> tokens_;
  std::size_t position_ = 0;

public:
  explicit TokenStream(const std::vector<Token> &tokens) : tokens_(tokens) {
    if (tokens_.empty() || tokens_.back().type != TokenType::End)
      throw std::invalid_argument("Missing End token");
  }

  Token peek(std::size_t offset = 0) const {
    return offset < tokens_.size() - position_ ? tokens_[position_ + offset] : tokens_.back();
  }

  bool check(TokenType type) const { return tokens_[position_].type == type; }

  bool eof() const { return check(TokenType::End); }

  Token consume() {
    const auto token = peek();
    if (!eof())
      ++position_;
    return token;
  }

  bool match(TokenType type) {
    if (!check(type))
      return false;
    if (!eof())
      ++position_;
    return true;
  }

  Token expect(TokenType type) {
    if (!check(type))
      fail(std::string("Expected ") + to_string(type));
    return consume();
  }

  void skip(TokenType type) {
    while (!eof() && check(type))
      ++position_;
  }

  std::size_t position() const { return position_; }

  void rewind(std::size_t position) {
    if (position >= tokens_.size())
      fail("Invalid position");
    position_ = position;
  }

  [[noreturn]] void fail(const std::string &message) const {
    const auto token = peek();
    throw std::runtime_error(std::to_string(token.line) + ":" + std::to_string(token.column) + ": " + message);
  }
};

enum class ValueType {
  String,
  Integer,
  Float,
  Boolean,
  OffsetDateTime,
  LocalDateTime,
  LocalDate,
  LocalTime,
  Array,
  Table
};

struct Value;
using Table = std::map<std::string, Value>;
using Array = std::vector<Value>;
using Time = std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds>;

struct Value {
  ValueType type = ValueType::Table;
  std::string string;
  std::int64_t integer = 0;
  double floating = 0.0;
  bool boolean = false;
  Array array;
  Table table;
  // UTC instant for OffsetDateTime only; original text is retained in string.
  Time time;

  bool is(ValueType expected) const { return type == expected; }
  bool contains(const std::string &key) const { return is(ValueType::Table) && table.count(key) != 0; }
  Value at(const std::string &key) const { return table.at(key); }
  Value at(std::size_t index) const { return array.at(index); }

private:
  // Parser metadata: TOML distinguishes implicit, explicit and sealed tables.
  enum class TableKind {
    Implicit,
    Explicit,
    Dotted,
    Inline
  };
  TableKind table_kind_ = TableKind::Implicit;
  bool array_of_tables_ = false;
  friend class Parser;
};

class Parser {
public:
  explicit Parser(const std::vector<Token> &tokens) : stream_(tokens) {}

  Value parse() {
    stream_.rewind(0);
    Value document;
    std::vector<std::string> current_path;
    skip_trivia();
    while (!stream_.eof()) {
      if (stream_.check(TokenType::LeftBracket)) {
        current_path = parse_header(document);
      } else {
        parse_assignment(resolve_table(document, current_path), 0);
      }
      skip_whitespace();
      stream_.match(TokenType::Comment);
      if (!stream_.eof())
        stream_.expect(TokenType::Newline);
      skip_trivia();
    }
    return document;
  }

private:
  TokenStream stream_;

  [[noreturn]] void fail(const std::string &message) const { stream_.fail(message); }
  void skip_whitespace() { stream_.skip(TokenType::Whitespace); }
  void skip_trivia() {
    while (stream_.check(TokenType::Whitespace) || stream_.check(TokenType::Newline) ||
           stream_.check(TokenType::Comment)) {
      stream_.consume();
    }
  }

  std::string parse_key() {
    skip_whitespace();
    const auto token = stream_.peek();
    if (token.type == TokenType::BasicString || token.type == TokenType::LiteralString) {
      stream_.consume();
      return decode_string(token);
    }
    if (token.type != TokenType::Bare || token.text.empty())
      fail("Expected a key");
    for (const auto character : token.text) {
      if (!details::is_digit(character) && !(character >= 'a' && character <= 'z') &&
          !(character >= 'A' && character <= 'Z') && character != '_' && character != '-')
        fail("Invalid bare key");
    }
    stream_.consume();
    return token.text;
  }

  std::vector<std::string> parse_path() {
    std::vector<std::string> path{parse_key()};
    skip_whitespace();
    while (stream_.match(TokenType::Dot)) {
      if (path.size() >= 256)
        fail("Key nesting limit exceeded");
      path.push_back(parse_key());
      skip_whitespace();
    }
    return path;
  }

  void require_table(const Value &value) const {
    if (!value.is(ValueType::Table) || value.table_kind_ == Value::TableKind::Inline)
      fail("Cannot extend table");
  }

  Value &latest_table(Value &value) {
    if (value.array_of_tables_)
      return value.array.back();
    return value;
  }

  Value &resolve_table(Value &table, const std::vector<std::string> &path, std::size_t position = 0) {
    if (position == path.size())
      return table;
    return resolve_table(latest_table(table.table.at(path[position])), path, position + 1);
  }

  Value &header_parent(Value &table, const std::vector<std::string> &path, std::size_t position = 0) {
    require_table(table);
    if (position + 1 == path.size())
      return table;
    auto &child = latest_table(table.table[path[position]]);
    return header_parent(child, path, position + 1);
  }

  std::vector<std::string> parse_header(Value &document) {
    stream_.expect(TokenType::LeftBracket);
    const bool array_of_tables = stream_.match(TokenType::LeftBracket);
    const auto path = parse_path();
    stream_.expect(TokenType::RightBracket);
    if (array_of_tables)
      stream_.expect(TokenType::RightBracket);
    auto &parent = header_parent(document, path);
    const auto key = path.back();
    const bool exists = parent.contains(key);
    auto &value = parent.table[key];
    if (array_of_tables) {
      if (!exists) {
        value.type = ValueType::Array;
        value.array_of_tables_ = true;
      }
      if (!value.array_of_tables_)
        fail("Expected array of tables");
      Value element;
      element.table_kind_ = Value::TableKind::Explicit;
      value.array.push_back(element);
    } else {
      require_table(value);
      if (value.table_kind_ != Value::TableKind::Implicit)
        fail("Table already defined: " + key);
      value.table_kind_ = Value::TableKind::Explicit;
    }
    return path;
  }

  void assign(Value &table, const std::vector<std::string> &path, const Value &value, std::size_t position = 0) {
    require_table(table);
    const auto key = path[position];
    if (position + 1 == path.size()) {
      if (!table.table.emplace(key, value).second)
        fail("Duplicate key: " + key);
      return;
    }
    auto &child = table.table[key];
    require_table(child);
    if (child.table_kind_ == Value::TableKind::Explicit)
      fail("Cannot redefine explicit table");
    child.table_kind_ = Value::TableKind::Dotted;
    assign(child, path, value, position + 1);
  }

  void parse_assignment(Value &table, std::size_t depth) {
    const auto path = parse_path();
    stream_.expect(TokenType::Equal);
    const auto value = parse_value(depth);
    assign(table, path, value);
  }

  Value parse_value(std::size_t depth) {
    if (depth > 256)
      fail("Nesting limit exceeded");
    skip_whitespace();
    switch (stream_.peek().type) {
    case TokenType::BasicString:
    case TokenType::LiteralString:
    case TokenType::MultilineBasicString:
    case TokenType::MultilineLiteralString: {
      Value value;
      value.type = ValueType::String;
      value.string = decode_string(stream_.consume());
      return value;
    }
    case TokenType::LeftBracket:
      return parse_array(depth + 1);
    case TokenType::LeftBrace:
      return parse_inline_table(depth + 1);
    case TokenType::Bare:
      return parse_scalar();
    default:
      fail("Expected value");
    }
  }

  Value parse_array(std::size_t depth) {
    stream_.expect(TokenType::LeftBracket);
    Value value;
    value.type = ValueType::Array;
    skip_trivia();
    while (!stream_.match(TokenType::RightBracket)) {
      value.array.push_back(parse_value(depth));
      skip_trivia();
      if (stream_.match(TokenType::RightBracket))
        break;
      stream_.expect(TokenType::Comma);
      skip_trivia();
    }
    return value;
  }

  Value parse_inline_table(std::size_t depth) {
    stream_.expect(TokenType::LeftBrace);
    Value value;
    skip_trivia();
    while (!stream_.match(TokenType::RightBrace)) {
      parse_assignment(value, depth);
      skip_trivia();
      if (stream_.match(TokenType::RightBrace))
        break;
      stream_.expect(TokenType::Comma);
      skip_trivia();
    }
    value.table_kind_ = Value::TableKind::Inline;
    return value;
  }

  static bool is_leap_year(int year) { return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0); }

  Time offset_time(const std::string &text, int year, int month, int day, std::size_t offset_position) {
    // Unix epoch, independent of the host's local timezone.
    std::int64_t days = 0;
    for (int current_year = 1970; current_year < year; ++current_year)
      days += is_leap_year(current_year) ? 366 : 365;
    for (int current_year = year; current_year < 1970; ++current_year)
      days -= is_leap_year(current_year) ? 366 : 365;
    const int month_lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int current_month = 1; current_month < month; ++current_month)
      days += month_lengths[current_month - 1] + (current_month == 2 && is_leap_year(year) ? 1 : 0);
    days += day - 1;
    const int hour = read_number(text, 11, 2);
    const int minute = read_number(text, 14, 2);
    const int second = text[16] == ':' ? read_number(text, 17, 2) : 0;
    int milliseconds = 0;
    if (offset_position > 19 && text[19] == '.') {
      int multiplier = 100;
      for (std::size_t position = 20; position < offset_position && multiplier > 0; ++position) {
        milliseconds += (text[position] - '0') * multiplier;
        multiplier /= 10;
      }
    }

    int offset_minutes = 0;
    if (text[offset_position] == '+' || text[offset_position] == '-') {
      offset_minutes = read_number(text, offset_position + 1, 2) * 60 + read_number(text, offset_position + 4, 2);
      if (text[offset_position] == '-')
        offset_minutes = -offset_minutes;
    }
    const auto seconds = days * 86400 + hour * 3600 + minute * 60 + second - offset_minutes * 60;
    return Time(std::chrono::milliseconds(seconds * 1000 + milliseconds));
  }

  std::string decode_string(const Token &token) {
    const bool basic = token.type == TokenType::BasicString || token.type == TokenType::MultilineBasicString;
    const bool multiline =
        token.type == TokenType::MultilineBasicString || token.type == TokenType::MultilineLiteralString;
    const std::size_t delimiter = multiline ? 3 : 1;
    if (token.text.size() < 2 * delimiter)
      fail("Invalid string");
    const auto text = token.text.substr(delimiter, token.text.size() - 2 * delimiter);
    std::size_t position = 0;
    if (multiline) {
      if (text.compare(0, 2, "\r\n") == 0)
        position = 2;
      else if (!text.empty() && text[0] == '\n')
        position = 1;
    }

    std::string result;
    while (position < text.size()) {
      char character = text[position++];
      if (character == '\r') {
        if (position == text.size() || text[position++] != '\n')
          fail("Invalid newline");
        result += '\n';
        continue;
      }
      if (!basic || character != '\\') {
        result += character;
        continue;
      }
      if (position == text.size())
        fail("Incomplete escape");
      if (multiline && (details::is_whitespace(text[position]) || details::is_newline(text[position]))) {
        while (position < text.size() && details::is_whitespace(text[position]))
          ++position;
        if (position == text.size() || !details::is_newline(text[position]))
          fail("Invalid continuation");
        while (position < text.size() &&
               (details::is_whitespace(text[position]) || details::is_newline(text[position])))
          ++position;
        continue;
      }
      character = text[position++];
      switch (character) {
      case 'b':
        result += '\b';
        break;
      case 't':
        result += '\t';
        break;
      case 'n':
        result += '\n';
        break;
      case 'f':
        result += '\f';
        break;
      case 'r':
        result += '\r';
        break;
      case 'e':
        result += '\x1B';
        break;
      case '"':
      case '\\':
        result += character;
        break;
      case 'x':
      case 'u':
      case 'U': {
        unsigned count = character == 'x' ? 2 : character == 'u' ? 4 : 8;
        std::uint32_t code_point = 0;
        while (count--) {
          if (position == text.size())
            fail("Incomplete Unicode escape");
          const auto digit = details::hex_digit(text[position++]);
          if (digit < 0)
            fail("Invalid hex escape");
          code_point = (code_point << 4) | static_cast<unsigned>(digit);
        }
        result += utf8::encode(code_point);
        break;
      }
      default:
        fail("Invalid escape");
      }
    }
    return result;
  }

  std::int64_t parse_integer(const std::string &text) {
    std::size_t position = 0;
    bool negative = false;
    int base = 10;
    if (text[position] == '+' || text[position] == '-') {
      negative = text[position] == '-';
      ++position;
    }
    if (position == 0 && text.size() > 1 && text[0] == '0') {
      if (text[1] == 'x')
        base = 16;
      else if (text[1] == 'o')
        base = 8;
      else if (text[1] == 'b')
        base = 2;
      if (base != 10)
        position = 2;
    }
    if (position == text.size())
      fail("Missing digits");
    if (base == 10 && text[position] == '0' && position + 1 < text.size())
      fail("Leading zero");
    const auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    const auto limit = maximum + (negative ? 1 : 0);
    std::uint64_t result = 0;
    bool previous_digit = false;
    for (; position < text.size(); ++position) {
      if (text[position] == '_') {
        if (!previous_digit)
          fail("Invalid underscore");
        previous_digit = false;
        continue;
      }
      const auto digit = details::hex_digit(text[position]);
      if (digit < 0 || digit >= base)
        fail("Invalid integer");
      if (result > (limit - digit) / base)
        fail("Integer overflow");
      result = result * base + digit;
      previous_digit = true;
    }
    if (!previous_digit)
      fail("Invalid integer ending");
    if (negative && result == maximum + 1)
      return std::numeric_limits<std::int64_t>::min();
    return negative ? -static_cast<std::int64_t>(result) : static_cast<std::int64_t>(result);
  }

  std::size_t scan_digits(const std::string &text, std::size_t position) {
    if (position >= text.size() || !details::is_digit(text[position]))
      fail("Expected digit");
    ++position;
    while (position < text.size()) {
      if (details::is_digit(text[position]))
        ++position;
      else if (text[position] == '_') {
        ++position;
        if (position == text.size() || !details::is_digit(text[position]))
          fail("Invalid underscore");
        ++position;
      } else
        break;
    }
    return position;
  }

  double parse_float(const std::string &text) {
    std::size_t position = 0;
    if (text[position] == '+' || text[position] == '-')
      ++position;
    const auto start = position;
    position = scan_digits(text, position);
    if (text[start] == '0' && position - start > 1)
      fail("Leading zero");
    bool has_fraction_or_exponent = false;
    if (position < text.size() && text[position] == '.') {
      has_fraction_or_exponent = true;
      position = scan_digits(text, position + 1);
    }
    if (position < text.size() && (text[position] == 'e' || text[position] == 'E')) {
      has_fraction_or_exponent = true;
      ++position;
      if (position < text.size() && (text[position] == '+' || text[position] == '-'))
        ++position;
      position = scan_digits(text, position);
    }
    if (!has_fraction_or_exponent || position != text.size())
      fail("Invalid float");
    std::string normalized;
    for (const auto character : text)
      if (character != '_')
        normalized += character;
    std::istringstream input(normalized);
    input.imbue(std::locale::classic());
    double result = 0;
    input >> result;
    if (input.fail() || !input.eof())
      fail("Float out of range");
    return result;
  }

  int read_number(const std::string &text, std::size_t position, std::size_t count) {
    if (position > text.size() || count > text.size() - position)
      fail("Incomplete date/time");
    int result = 0;
    while (count--) {
      if (!details::is_digit(text[position]))
        fail("Invalid date/time");
      result = result * 10 + text[position++] - '0';
    }
    return result;
  }

  std::size_t validate_time(const std::string &text, std::size_t position) {
    if (position > text.size() || text.size() - position < 5 || text[position + 2] != ':')
      fail("Invalid time");
    if (read_number(text, position, 2) > 23 || read_number(text, position + 3, 2) > 59)
      fail("Invalid time");
    position += 5;
    if (position < text.size() && text[position] == ':') {
      if (read_number(text, position + 1, 2) > 60)
        fail("Invalid second");
      position += 3;
      if (position < text.size() && text[position] == '.') {
        ++position;
        const auto start = position;
        while (position < text.size() && details::is_digit(text[position]))
          ++position;
        if (position == start)
          fail("Missing fractional seconds");
      }
    }
    return position;
  }

  Value parse_datetime(const std::string &text) {
    Value value;
    value.string = text;
    const bool has_date = text.size() >= 10 && text[4] == '-' && text[7] == '-';
    if (!has_date) {
      if (validate_time(text, 0) != text.size())
        fail("Invalid local time");
      value.type = ValueType::LocalTime;
      return value;
    }
    const int year = read_number(text, 0, 4), month = read_number(text, 5, 2), day = read_number(text, 8, 2);
    if (month < 1 || month > 12)
      fail("Invalid month");
    const int days = month == 2 ? 28 + (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))
                                : (month == 4 || month == 6 || month == 9 || month == 11 ? 30 : 31);
    if (day < 1 || day > days)
      fail("Invalid day");
    if (text.size() == 10) {
      value.type = ValueType::LocalDate;
      return value;
    }
    if (text[10] != 'T' && text[10] != 't' && text[10] != ' ')
      fail("Invalid date separator");
    auto position = validate_time(text, 11);
    if (position == text.size()) {
      value.type = ValueType::LocalDateTime;
      return value;
    }
    if (text[position] == 'Z' || text[position] == 'z') {
      if (position + 1 != text.size())
        fail("Invalid offset");
    } else {
      if ((text[position] != '+' && text[position] != '-') || text.size() - position != 6 ||
          text[position + 3] != ':' || read_number(text, position + 1, 2) > 23 ||
          read_number(text, position + 4, 2) > 59)
        fail("Invalid offset");
    }
    value.type = ValueType::OffsetDateTime;
    value.time = offset_time(text, year, month, day, position);
    return value;
  }

  Value parse_scalar() {
    auto text = stream_.expect(TokenType::Bare).text;
    while (true) {
      if (stream_.check(TokenType::Bare) || stream_.check(TokenType::Dot))
        text += stream_.consume().text;
      else if (
          text.size() == 10 && text[4] == '-' && text[7] == '-' && stream_.check(TokenType::Whitespace) &&
          stream_.peek().text == " " && stream_.peek(1).type == TokenType::Bare &&
          stream_.peek(1).text.find(':') != std::string::npos)
        text += stream_.consume().text;
      else
        break;
    }

    Value value;
    if (text == "true" || text == "false") {
      value.type = ValueType::Boolean;
      value.boolean = text == "true";
    } else if (text == "inf" || text == "+inf" || text == "-inf" || text == "nan" || text == "+nan" || text == "-nan") {
      value.type = ValueType::Float;
      value.floating = std::copysign(
          text.find("inf") != std::string::npos ? std::numeric_limits<double>::infinity()
                                                : std::numeric_limits<double>::quiet_NaN(),
          text[0] == '-' ? -1.0 : 1.0);
    } else if ((text.size() >= 10 && text[4] == '-' && text[7] == '-') || text.find(':') != std::string::npos)
      value = parse_datetime(text);
    else if (
        text.compare(0, 2, "0x") == 0 || text.compare(0, 2, "0o") == 0 || text.compare(0, 2, "0b") == 0 ||
        text.find_first_of(".eE") == std::string::npos) {
      value.type = ValueType::Integer;
      value.integer = parse_integer(text);
    } else {
      value.type = ValueType::Float;
      value.floating = parse_float(text);
    }
    return value;
  }
};

inline Value parse(const std::string &source) {
  Lexer lexer(source);
  Parser parser(lexer.tokenize());
  return parser.parse();
}

} // namespace toml
