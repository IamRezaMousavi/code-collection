#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <list>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace utils {

namespace color {
constexpr const char *reset = "\033[0m";
constexpr const char *dim = "\033[2m";
constexpr const char *gray = "\033[90m";
constexpr const char *bright_green = "\033[92m";
constexpr const char *bright_yellow = "\033[93m";
constexpr const char *bright_red = "\033[91m";
} // namespace color

inline std::atomic<bool> &color_flag() {
  static std::atomic<bool> flag(true);
  return flag;
}

inline bool color_enabled() {
  return color_flag().load(std::memory_order_relaxed);
}

inline void set_color_enabled(const bool enabled) {
  color_flag().store(enabled, std::memory_order_relaxed);
}

inline const char *c(const char *code) {
  return color_enabled() ? code : "";
}

// ---------- print_value (SFINAE) ----------
template <typename T>
typename std::enable_if<std::is_same<T, bool>::value>::type print_value(std::ostream &os, const T &value) {
  os << (value ? "true" : "false");
}

template <typename T>
typename std::enable_if<std::is_same<T, char>::value>::type print_value(std::ostream &os, const T &value) {
  os << '\'' << value << '\'';
}

template <typename T>
typename std::enable_if<std::is_same<T, unsigned char>::value || std::is_same<T, signed char>::value>::type
print_value(std::ostream &os, const T &value) {
  os << static_cast<int>(value);
}

template <typename T>
typename std::enable_if<
    std::is_same<T, std::string>::value || std::is_same<T, const char *>::value || std::is_same<T, char *>::value>::type
print_value(std::ostream &os, const T &value) {
  os << value;
}

template <typename T>
typename std::enable_if<
    std::is_pointer<T>::value &&
    std::is_same<typename std::remove_cv<typename std::remove_pointer<T>::type>::type, char>::value>::type
print_value(std::ostream &os, const T &value) {
  os << (value ? value : "(null)");
}

template <typename T>
typename std::enable_if<
    !std::is_same<T, bool>::value && !std::is_same<T, char>::value && !std::is_same<T, unsigned char>::value &&
    !std::is_same<T, signed char>::value && !std::is_same<T, std::string>::value &&
    !std::is_same<T, const char *>::value && !std::is_same<T, char *>::value &&
    !(std::is_pointer<T>::value &&
      std::is_same<typename std::remove_cv<typename std::remove_pointer<T>::type>::type, char>::value)>::type
print_value(std::ostream &os, const T &value) {
  os << value;
}

// ---------- index_sequence (C++11) ----------
template <std::size_t... I>
struct index_sequence {};

template <std::size_t N, std::size_t... I>
struct make_index_sequence : make_index_sequence<N - 1, N - 1, I...> {};

template <std::size_t... I>
struct make_index_sequence<0, I...> {
  typedef index_sequence<I...> type;
};

} // namespace utils

// ---------- container pretty-print ----------
template <typename T, typename A>
std::ostream &operator<<(std::ostream &os, const std::vector<T, A> &values) {
  os << '[';
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i)
      os << ", ";
    utils::print_value(os, values[i]);
  }
  return os << ']';
}

template <typename T, typename A>
std::ostream &operator<<(std::ostream &os, const std::list<T, A> &values) {
  os << '[';
  bool first = true;
  for (typename std::list<T, A>::const_iterator it = values.begin(); it != values.end(); ++it) {
    if (!first)
      os << ", ";
    first = false;
    utils::print_value(os, *it);
  }
  return os << ']';
}

template <typename T, typename C, typename A>
std::ostream &operator<<(std::ostream &os, const std::set<T, C, A> &values) {
  os << '{';
  bool first = true;
  for (typename std::set<T, C, A>::const_iterator it = values.begin(); it != values.end(); ++it) {
    if (!first)
      os << ", ";
    first = false;
    utils::print_value(os, *it);
  }
  return os << '}';
}

template <typename T, typename H, typename E, typename A>
std::ostream &operator<<(std::ostream &os, const std::unordered_set<T, H, E, A> &values) {
  os << '{';
  bool first = true;
  for (typename std::unordered_set<T, H, E, A>::const_iterator it = values.begin(); it != values.end(); ++it) {
    if (!first)
      os << ", ";
    first = false;
    utils::print_value(os, *it);
  }
  return os << '}';
}

template <typename K, typename V, typename C, typename A>
std::ostream &operator<<(std::ostream &os, const std::map<K, V, C, A> &values) {
  os << '{';
  bool first = true;
  for (typename std::map<K, V, C, A>::const_iterator it = values.begin(); it != values.end(); ++it) {
    if (!first)
      os << ", ";
    first = false;
    utils::print_value(os, it->first);
    os << ": ";
    utils::print_value(os, it->second);
  }
  return os << '}';
}

template <typename K, typename V, typename H, typename E, typename A>
std::ostream &operator<<(std::ostream &os, const std::unordered_map<K, V, H, E, A> &values) {
  os << '{';
  bool first = true;
  for (typename std::unordered_map<K, V, H, E, A>::const_iterator it = values.begin(); it != values.end(); ++it) {
    if (!first)
      os << ", ";
    first = false;
    utils::print_value(os, it->first);
    os << ": ";
    utils::print_value(os, it->second);
  }
  return os << '}';
}

template <typename A, typename B>
std::ostream &operator<<(std::ostream &os, const std::pair<A, B> &value) {
  os << '(';
  utils::print_value(os, value.first);
  os << ", ";
  utils::print_value(os, value.second);
  return os << ')';
}

template <typename T, std::size_t N>
std::ostream &operator<<(std::ostream &os, const std::array<T, N> &values) {
  os << '[';
  for (std::size_t i = 0; i < N; ++i) {
    if (i)
      os << ", ";
    utils::print_value(os, values[i]);
  }
  return os << ']';
}

namespace utils {

template <typename Tuple, std::size_t... I>
void print_tuple(std::ostream &os, const Tuple &value, index_sequence<I...>) {
  os << '(';
  std::size_t index = 0;
  (void)std::initializer_list<int>{(os << (index++ == 0 ? "" : ", "), print_value(os, std::get<I>(value)), 0)...};
  os << ')';
}

} // namespace utils

template <typename... Ts>
std::ostream &operator<<(std::ostream &os, const std::tuple<Ts...> &value) {
  utils::print_tuple(os, value, typename utils::make_index_sequence<sizeof...(Ts)>::type());
  return os;
}

// ---------- Logger (synchronous + thread-safe) ----------
namespace logger {

enum class Level : std::uint8_t {
  Debug = 0,
  Info = 1,
  Warn = 2,
  Error = 3,
  Off = 4
};

namespace detail {

class Logger {
public:
  static Logger &instance() {
    static Logger instance;
    return instance;
  }

  void set_level(const Level level) { level_.store(level, std::memory_order_relaxed); }

  Level level() const { return level_.load(std::memory_order_relaxed); }

  void set_file(const std::string &filename) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (file_.is_open())
      file_.close();

    if (!filename.empty()) {
      file_.open(filename.c_str(), std::ios::app);
      if (file_.is_open()) {
        out_ = &file_;
        utils::set_color_enabled(false);
      } else {
        out_ = &std::cout;
        utils::set_color_enabled(true);
      }
    } else {
      out_ = &std::cout;
      utils::set_color_enabled(true);
    }
  }

  void write(const Level level, const std::string &line) {
    if (level < level_.load(std::memory_order_relaxed))
      return;

    std::lock_guard<std::mutex> lock(mutex_);
    *out_ << line;
    if (out_ == &std::cout)
      out_->flush();
  }

  void flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    out_->flush();
  }

  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;

private:
  Logger() : level_(Level::Info), out_(&std::cout) {
#if defined(_WIN32)
    enable_windows_ansi();
#endif
  }

  ~Logger() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_.is_open())
      file_.close();
  }

#if defined(_WIN32)
  static void enable_windows_ansi() {
    const HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(handle, &mode))
      SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  }
#endif

  std::mutex mutex_;
  std::atomic<Level> level_;
  std::ofstream file_;
  std::ostream *out_;
};

inline std::string timestamp() {
  using namespace std::chrono;

  const system_clock::time_point now = system_clock::now();
  const std::time_t time = system_clock::to_time_t(now);
  std::tm local_time;

#if defined(_WIN32)
  localtime_s(&local_time, &time);
#else
  localtime_r(&time, &local_time);
#endif

  char buffer[32];
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time);
  return buffer;
}

inline const char *level_color(const Level level) {
  using namespace utils;

  switch (level) {
  case Level::Debug:
    return c(color::gray);
  case Level::Info:
    return c(color::bright_green);
  case Level::Warn:
    return c(color::bright_yellow);
  case Level::Error:
    return c(color::bright_red);
  default:
    return "";
  }
}

template <typename... Args>
std::string build(const Args &...args) {
  std::ostringstream stream;
  (void)std::initializer_list<int>{(stream << args, 0)...};
  return stream.str();
}

template <typename... Args>
std::string make_line(const Level level, const char *label, const Args &...args) {
  using namespace utils;

  std::string line;
  line.reserve(128);
  line += c(color::dim);
  line += '[';
  line += timestamp();
  line += "] ";
  line += level_color(level);
  line += label;
  line += c(color::reset);
  line += ' ';
  line += build(args...);
  line += '\n';
  return line;
}

} // namespace detail

template <typename... Args>
void debug(const Args &...args) {
  detail::Logger &instance = detail::Logger::instance();
  if (Level::Debug < instance.level())
    return;
  instance.write(Level::Debug, detail::make_line(Level::Debug, "DEBUG:", args...));
}

template <typename... Args>
void info(const Args &...args) {
  detail::Logger &instance = detail::Logger::instance();
  if (Level::Info < instance.level())
    return;
  instance.write(Level::Info, detail::make_line(Level::Info, "INFO:", args...));
}

template <typename... Args>
void warn(const Args &...args) {
  detail::Logger &instance = detail::Logger::instance();
  if (Level::Warn < instance.level())
    return;
  instance.write(Level::Warn, detail::make_line(Level::Warn, "WARN:", args...));
}

template <typename... Args>
void error(const Args &...args) {
  detail::Logger &instance = detail::Logger::instance();
  if (Level::Error < instance.level())
    return;
  instance.write(Level::Error, detail::make_line(Level::Error, "ERROR:", args...));
}

inline void set_level(const Level level) {
  detail::Logger::instance().set_level(level);
}

inline void set_file(const std::string &filename) {
  detail::Logger::instance().set_file(filename);
}

inline void flush() {
  detail::Logger::instance().flush();
}

inline void set_color(const bool enabled) {
  utils::set_color_enabled(enabled);
}

} // namespace logger

int main() {
  // 1. Basic values and character handling.
  const bool connected = true;
  const char grade = 'A';
  const unsigned char packet_type = 17;

  logger::info("Application started");
  logger::debug("connected=", connected, ", grade=", grade, ", packet_type=", packet_type);

  // 2. Standard containers.
  const std::vector<int> ports = {22, 53, 80, 443};
  const std::list<std::string> interfaces = {"lo", "eth0", "wlan0"};
  const std::set<std::string> allowed_hosts = {"localhost", "gateway.local"};
  const std::unordered_set<int> blocked_ports = {23, 135, 139, 445};

  logger::info("Listening ports: ", ports);
  logger::info("Network interfaces: ", interfaces);
  logger::info("Allowed hosts: ", allowed_hosts);
  logger::warn("Blocked ports: ", blocked_ports);

  // 3. Maps, pairs, arrays and tuples.
  const std::map<std::string, int> service_ports = {{"ssh", 22}, {"dns", 53}, {"http", 80}, {"https", 443}};

  const std::unordered_map<std::string, std::string> addresses = {{"gateway", "192.168.1.1"}, {"dns", "1.1.1.1"}};

  const std::pair<std::string, int> endpoint("https", 443);
  const std::array<int, 4> retry_delays = {{100, 250, 500, 1000}};
  const std::tuple<int, std::string, bool> client(42, "client-01", true);

  logger::info("Service ports: ", service_ports);
  logger::info("Addresses: ", addresses);
  logger::info("Selected endpoint: ", endpoint);
  logger::info("Retry delays (ms): ", retry_delays);
  logger::info("Client tuple: ", client);

  // 4. Change log level to suppress debug messages.
  logger::set_level(logger::Level::Warn);
  logger::debug("This debug message is intentionally hidden");
  logger::warn("Example warning: connection count is near the limit");

  // 5. Optionally write logs to a file.
  // Uncomment to append subsequent messages to application.log.
  // logger::set_file("application.log");
  // logger::set_level(logger::Level::Debug);
  // logger::info("This message is written to the log file");

  logger::flush();
  return 0;
}
