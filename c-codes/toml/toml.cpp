#include "toml.hpp"

#include <cassert>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

class Timer {
public:
  Timer() { start = std::chrono::steady_clock::now(); }

  ~Timer() { Stop(); }

  void Stop() {
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    std::cout << "Time difference = " << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count()
              << "[µs]" << std::endl;
    std::cout << "Time difference = " << std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()
              << "[ns]" << std::endl;
  }

private:
  std::chrono::steady_clock::time_point start;
};

int main() {
  std::ifstream file("conf.toml", std::ios::binary);
  assert(file.is_open());
  std::ostringstream buffer;
  buffer << file.rdbuf();
  toml::Lexer lexer(buffer.str());
  toml::Parser parser(lexer.tokenize());
  toml::Value document;
  {
    Timer timer;
    toml::Lexer lexer(buffer.str());
    toml::Parser parser(lexer.tokenize());
    document = parser.parse();
  }
  assert(document.is(toml::ValueType::Table));
  assert(document.table.size() == 6);
  assert(document.at("title").is(toml::ValueType::String));
  assert(document.at("title").string == "TOML 1.1 Configuration");

  // server
  const auto server = document.at("server");
  assert(server.is(toml::ValueType::Table));
  assert(server.table.size() == 4);
  assert(server.at("host").is(toml::ValueType::String));
  assert(server.at("host").string == "localhost");
  assert(server.at("port").is(toml::ValueType::Integer));
  assert(server.at("port").integer == 8080);
  assert(server.at("enabled").is(toml::ValueType::Boolean));
  assert(server.at("enabled").boolean == true);
  assert(server.at("timeout").is(toml::ValueType::Float));
  assert(server.at("timeout").floating == 3.5);

  // database
  const auto database = document.at("database");
  assert(database.is(toml::ValueType::Table));
  assert(database.table.size() == 3);
  assert(database.at("host").is(toml::ValueType::String));
  assert(database.at("host").string == "127.0.0.1");
  assert(database.at("port").is(toml::ValueType::Integer));
  assert(database.at("port").integer == 5432);
  assert(database.at("username").is(toml::ValueType::String));
  assert(database.at("username").string == "admin");

  // network
  const auto network = document.at("network");
  assert(network.is(toml::ValueType::Table));
  assert(network.table.size() == 2);
  assert(network.at("address").is(toml::ValueType::String));
  assert(network.at("address").string == "192.168.1.1");

  // application
  const auto application = document.at("application");
  assert(application.is(toml::ValueType::Table));
  assert(application.table.size() == 8);
  assert(application.at("version").is(toml::ValueType::String));
  assert(application.at("version").string == "1.1.0");
  assert(application.at("created").is(toml::ValueType::OffsetDateTime));
  assert(application.at("created").string == "2026-12-27T12:30:45Z");
  assert(application.at("start_time").is(toml::ValueType::LocalTime));
  assert(application.at("start_time").string == "08:30");
  assert(application.at("date").is(toml::ValueType::LocalDate));
  assert(application.at("date").string == "2026-12-27");
  assert(application.at("description").is(toml::ValueType::String));
  assert(application.at("description").string == "This is a multiline\nbasic string.\n");
  assert(application.at("script").is(toml::ValueType::String));
  assert(application.at("script").string == "#!/bin/bash\necho \"Hello World\"\n");

  // ports
  const auto ports = network.at("ports");
  assert(ports.is(toml::ValueType::Array));
  assert(ports.array.size() == 3);
  assert(ports.at(0).is(toml::ValueType::Integer));
  assert(ports.at(0).integer == 80);
  assert(ports.at(1).is(toml::ValueType::Integer));
  assert(ports.at(1).integer == 443);
  assert(ports.at(2).is(toml::ValueType::Integer));
  assert(ports.at(2).integer == 8080);

  // numbers
  const auto numbers = application.at("numbers");
  assert(numbers.is(toml::ValueType::Array));
  assert(numbers.array.size() == 7);
  assert(numbers.at(0).is(toml::ValueType::Integer));
  assert(numbers.at(0).integer == 123);
  assert(numbers.at(1).is(toml::ValueType::Integer));
  assert(numbers.at(1).integer == 255);
  assert(numbers.at(2).is(toml::ValueType::Integer));
  assert(numbers.at(2).integer == 493);
  assert(numbers.at(3).is(toml::ValueType::Integer));
  assert(numbers.at(3).integer == 10);
  assert(numbers.at(4).is(toml::ValueType::Integer));
  assert(numbers.at(4).integer == 1000000);
  assert(numbers.at(5).is(toml::ValueType::Float));
  assert(std::abs(numbers.at(5).floating - 3.14) < 1e-12);
  assert(numbers.at(6).is(toml::ValueType::Float));
  assert(numbers.at(6).floating == 1e10);

  // settings
  const auto settings = application.at("settings");
  assert(settings.is(toml::ValueType::Table));
  assert(settings.table.size() == 3);
  assert(settings.at("debug").is(toml::ValueType::Boolean));
  assert(settings.at("debug").boolean == true);
  assert(settings.at("timeout").is(toml::ValueType::Integer));
  assert(settings.at("timeout").integer == 30);
  assert(settings.at("retries").is(toml::ValueType::Integer));
  assert(settings.at("retries").integer == 5);

  // users
  const auto users = document.at("users");
  assert(users.is(toml::ValueType::Array));
  assert(users.array.size() == 2);

  // first_user
  const auto first_user = users.at(0);
  assert(first_user.is(toml::ValueType::Table));
  assert(first_user.table.size() == 2);
  assert(first_user.at("name").is(toml::ValueType::String));
  assert(first_user.at("name").string == "Ali");
  assert(first_user.at("age").is(toml::ValueType::Integer));
  assert(first_user.at("age").integer == 25);

  // second_user
  const auto second_user = users.at(1);
  assert(second_user.is(toml::ValueType::Table));
  assert(second_user.table.size() == 2);
  assert(second_user.at("name").is(toml::ValueType::String));
  assert(second_user.at("name").string == "Reza");
  assert(second_user.at("age").is(toml::ValueType::Integer));
  assert(second_user.at("age").integer == 30);

  // TOML 1.1: optional seconds; the parser preserves original text.
  toml::Lexer datetime_lexer(
      "local = 13:37\n"
      "utc = 1979-05-27 07:32Z\n"
      "offset = 1979-05-27 07:32-07:00\n"
      "datetime = 1979-05-27T07:32\n");
  toml::Parser datetime_parser(datetime_lexer.tokenize());
  const auto dates = datetime_parser.parse();
  assert(dates.at("local").is(toml::ValueType::LocalTime));
  assert(dates.at("local").string == "13:37");
  assert(dates.at("utc").is(toml::ValueType::OffsetDateTime));
  assert(dates.at("utc").string == "1979-05-27 07:32Z");
  assert(dates.at("offset").is(toml::ValueType::OffsetDateTime));
  assert(dates.at("offset").string == "1979-05-27 07:32-07:00");
  assert(dates.at("datetime").is(toml::ValueType::LocalDateTime));
  assert(dates.at("datetime").string == "1979-05-27T07:32");
  assert(dates.at("offset").time - dates.at("utc").time == std::chrono::hours(7));
  assert(document.contains("title"));
  assert(document.contains("server"));
  assert(document.contains("database"));
  assert(document.contains("network"));
  assert(document.contains("application"));
  assert(document.contains("users"));
  assert(!document.contains("unknown"));
  assert(!server.contains("unknown"));
  assert(!database.contains("password"));

  std::cout << "All tests passed successfully.\n";
  return 0;
}
