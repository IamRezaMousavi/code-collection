#include <mysql.h>

#include <cstdint>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct User {
  uint32_t id;
  std::string name;

  std::tm birthday;

  uint32_t salary;
  bool is_active;

  std::tm created_at;
  std::tm updated_at;
};

struct DBConfig {
  std::string host = "127.0.0.1";
  uint16_t port = 3306;
  std::string username = "reza";
  std::string password = "r";
  std::string dbname = "reza";
};

/**
 * Database wrapper class.
 */
class DBConnection {
public:
  explicit DBConnection(const DBConfig &dbconfig);
  ~DBConnection() = default;

  // non-copyable
  DBConnection(const DBConnection &) = delete;
  DBConnection &operator=(const DBConnection &) = delete;

  // movable
  DBConnection(DBConnection &&other) noexcept = default;
  DBConnection &operator=(DBConnection &&other) noexcept = default;

  std::vector<User> all();
  User select(uint32_t id);

  bool insert(const User &user);
  bool insert2(const User &user);
  bool remove(uint32_t id);

private:
  // custom deleters
  struct MysqlDeleter {
    void operator()(MYSQL *conn) const noexcept {
      if (conn)
        mysql_close(conn);
    }
  };

  struct MysqlStmtDeleter {
    void operator()(MYSQL_STMT *stmt) const noexcept {
      if (stmt)
        mysql_stmt_close(stmt);
    }
  };

  using MysqlPtr = std::unique_ptr<MYSQL, MysqlDeleter>;
  using MysqlStmtPtr = std::unique_ptr<MYSQL_STMT, MysqlStmtDeleter>;

  DBConfig config;
  MysqlPtr connection_;

  bool is_connected() const;
  void connect();
  void close();
  void init_table();
  void reconnect();
  MysqlStmtPtr prepare_statement();
};

DBConnection::DBConnection(const DBConfig &dbconfig) : config(dbconfig) {
  connect();
  init_table();
}

bool DBConnection::is_connected() const {
  if (!connection_)
    return false;
  return mysql_ping(connection_.get()) == 0;
}

void DBConnection::connect() {
  MYSQL *raw = mysql_init(nullptr);
  if (!raw)
    throw std::runtime_error("mysql_init failed");

  connection_.reset(raw);

  if (!mysql_real_connect(
          connection_.get(), config.host.c_str(), config.username.c_str(), config.password.c_str(),
          config.dbname.c_str(), config.port, nullptr, 0)) {
    std::string err = mysql_error(connection_.get());
    connection_.reset(); // closes the connection
    throw std::runtime_error(std::string("mysql_connect failed: ") + err);
  }
}

void DBConnection::close() {
  connection_.reset();
}

void DBConnection::reconnect() {
  close();
  connect();
}

void DBConnection::init_table() {
  const std::string create_table =
      "CREATE TABLE IF NOT EXISTS users ( "
      "id INT UNSIGNED PRIMARY KEY AUTO_INCREMENT, "
      "name VARCHAR(20), "
      "birthday DATE, "
      "salary INT UNSIGNED, "
      "is_active BOOLEAN NOT NULL DEFAULT TRUE, "
      "created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP, "
      "updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP"
      ")";

  if (mysql_query(connection_.get(), create_table.c_str()) != 0)
    throw std::runtime_error(mysql_error(connection_.get()));
}

DBConnection::MysqlStmtPtr DBConnection::prepare_statement() {
  MYSQL_STMT *raw = mysql_stmt_init(connection_.get());
  if (!raw)
    throw std::runtime_error("mysql_stmt_init failed");

  MysqlStmtPtr stmt(raw);

  const std::string query =
      "INSERT INTO users "
      "(name, birthday, salary, is_active) "
      "VALUES "
      "(?, ?, ?, ?)";

  if (mysql_stmt_prepare(stmt.get(), query.c_str(), query.size()) != 0)
    throw std::runtime_error(mysql_stmt_error(stmt.get()));

  return stmt;
}

User DBConnection::select(uint32_t id) {
  User user{};

  try {
    if (!is_connected())
      reconnect();

    const std::string query =
        "SELECT id, name, birthday, salary, is_active, "
        "created_at, updated_at FROM users WHERE id = ?";

    MysqlStmtPtr stmt(mysql_stmt_init(connection_.get()));

    if (!stmt)
      throw std::runtime_error("mysql_stmt_init failed");

    if (mysql_stmt_prepare(stmt.get(), query.c_str(), query.size()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    MYSQL_BIND bind{};
    bind.buffer_type = MYSQL_TYPE_LONG;
    bind.buffer = &id;
    bind.is_unsigned = true;

    if (mysql_stmt_bind_param(stmt.get(), &bind) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    if (mysql_stmt_execute(stmt.get()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    MYSQL_RES *raw_res = mysql_stmt_result_metadata(stmt.get());
    if (!raw_res)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    std::unique_ptr<MYSQL_RES, decltype(&mysql_free_result)> result(raw_res, mysql_free_result);

    MYSQL_BIND results[7]{};

    char id_buffer[32]{};
    char name_buffer[51]{};
    char birthday_buffer[11]{};
    char salary_buffer[32]{};
    char active_buffer[2]{};
    char created_buffer[20]{};
    char updated_buffer[20]{};

    char *buffers[] = {id_buffer,     name_buffer,    birthday_buffer, salary_buffer,
                       active_buffer, created_buffer, updated_buffer};

    unsigned long buffer_sizes[] = {sizeof(id_buffer),     sizeof(name_buffer),   sizeof(birthday_buffer),
                                    sizeof(salary_buffer), sizeof(active_buffer), sizeof(created_buffer),
                                    sizeof(updated_buffer)};

    unsigned long lengths[7]{};
    my_bool is_null[7]{};
    my_bool errors[7]{};

    for (size_t i = 0; i < 7; ++i) {
      results[i].buffer_type = MYSQL_TYPE_STRING;
      results[i].buffer = buffers[i];
      results[i].buffer_length = buffer_sizes[i];
      results[i].length = &lengths[i];
      results[i].is_null = &is_null[i];
      results[i].error = &errors[i];
    }

    if (mysql_stmt_bind_result(stmt.get(), results) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    if (mysql_stmt_store_result(stmt.get()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    int status = mysql_stmt_fetch(stmt.get());

    if (status == MYSQL_NO_DATA)
      return user;

    if (status != 0 && status != MYSQL_DATA_TRUNCATED)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    if (!is_null[0])
      user.id = static_cast<uint32_t>(std::stoul(id_buffer));

    if (!is_null[1])
      user.name.assign(name_buffer, lengths[1]);

    if (!is_null[2]) {
      std::istringstream ss(birthday_buffer);
      ss >> std::get_time(&user.birthday, "%Y-%m-%d");
    }

    if (!is_null[3])
      user.salary = static_cast<uint32_t>(std::stoul(salary_buffer));

    if (!is_null[4])
      user.is_active = active_buffer[0] == '1';

    if (!is_null[5]) {
      std::istringstream ss(created_buffer);
      ss >> std::get_time(&user.created_at, "%Y-%m-%d %H:%M:%S");
    }

    if (!is_null[6]) {
      std::istringstream ss(updated_buffer);
      ss >> std::get_time(&user.updated_at, "%Y-%m-%d %H:%M:%S");
    }

  } catch (const std::exception &e) {
    std::cerr << "DB select error: " << e.what() << '\n';
  }

  return user;
}

std::vector<User> DBConnection::all() {
  std::vector<User> users;

  try {
    if (!is_connected())
      reconnect();

    const std::string query =
        "SELECT id, name, birthday, salary, is_active, "
        "created_at, updated_at FROM users";
    if (mysql_query(connection_.get(), query.c_str()) != 0)
      throw std::runtime_error(mysql_error(connection_.get()));

    MYSQL_RES *raw_result = mysql_store_result(connection_.get());
    if (!raw_result)
      throw std::runtime_error(mysql_error(connection_.get()));

    std::unique_ptr<MYSQL_RES, decltype(&mysql_free_result)> result(raw_result, mysql_free_result);

    MYSQL_ROW row;

    while ((row = mysql_fetch_row(result.get()))) {
      User user{};

      // id
      if (row[0])
        user.id = static_cast<uint32_t>(std::stoul(row[0]));

      // name
      if (row[1])
        user.name = row[1];

      // birthday
      if (row[2]) {
        std::istringstream ss(row[2]);
        ss >> std::get_time(&user.birthday, "%Y-%m-%d");
      }

      // salary
      if (row[3])
        user.salary = static_cast<uint32_t>(std::stoul(row[3]));

      // is_active
      if (row[4])
        user.is_active = std::string(row[4]) == "1";

      // created_at
      if (row[5]) {
        std::istringstream ss(row[5]);
        ss >> std::get_time(&user.created_at, "%Y-%m-%d %H:%M:%S");
      }

      // updated_at
      if (row[6]) {
        std::istringstream ss(row[6]);
        ss >> std::get_time(&user.updated_at, "%Y-%m-%d %H:%M:%S");
      }

      users.push_back(user);
    }

    if (mysql_errno(connection_.get()) != 0)
      throw std::runtime_error(mysql_error(connection_.get()));

  } catch (const std::exception &e) {
    std::cerr << "DB select error: " << e.what() << '\n';
  }

  return users;
}

static std::string datetime_to_string(const std::tm &value, bool date_only = false) {
  std::ostringstream oss;
  oss << std::put_time(&value, date_only ? "%Y-%m-%d" : "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

bool DBConnection::insert(const User &user) {
  try {
    if (!is_connected()) {
      reconnect();
    }

    auto stmt = prepare_statement();

    const std::vector<std::string> values{
        user.name, datetime_to_string(user.birthday, true), std::to_string(user.salary), user.is_active ? "1" : "0"};

    std::vector<MYSQL_BIND> binds(values.size(), MYSQL_BIND{});
    std::vector<unsigned long> lengths(values.size());

    for (size_t i = 0; i < values.size(); ++i) {
      if (values[i] == "NULL") {
        binds[i].buffer_type = MYSQL_TYPE_NULL;
      } else {
        binds[i].buffer_type = MYSQL_TYPE_STRING;
        binds[i].buffer = const_cast<char *>(values[i].data());
        lengths[i] = static_cast<unsigned long>(values[i].size());
        binds[i].buffer_length = lengths[i];
        binds[i].length = &lengths[i];
      }
    }

    if (mysql_stmt_bind_param(stmt.get(), binds.data()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    if (mysql_stmt_execute(stmt.get()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

  } catch (std::exception &e) {
    std::cerr << "db insert error: " << e.what() << "\n";
    return false;
  }
  std::cout << "db insert dns successfully\n";
  return true;
}

bool DBConnection::insert2(const User &user) {
  try {
    if (!is_connected())
      reconnect();

    auto stmt = prepare_statement();

    MYSQL_BIND binds[5]{};

    // name
    binds[0].buffer_type = MYSQL_TYPE_STRING;
    binds[0].buffer = const_cast<char *>(user.name.data());
    binds[0].buffer_length = user.name.size();

    // birthday
    MYSQL_TIME birthday{};
    birthday.year = user.birthday.tm_year + 1900;
    birthday.month = user.birthday.tm_mon + 1;
    birthday.day = user.birthday.tm_mday;
    birthday.time_type = MYSQL_TIMESTAMP_DATE;

    binds[2].buffer_type = MYSQL_TYPE_DATE;
    binds[2].buffer = &birthday;

    // salary
    uint32_t salary = user.salary;

    binds[3].buffer_type = MYSQL_TYPE_LONG;
    binds[3].buffer = &salary;
    binds[3].is_unsigned = true;

    // is_active
    signed char is_active = user.is_active ? 1 : 0;

    binds[4].buffer_type = MYSQL_TYPE_TINY;
    binds[4].buffer = &is_active;

    if (mysql_stmt_bind_param(stmt.get(), binds) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    if (mysql_stmt_execute(stmt.get()) != 0)
      throw std::runtime_error(mysql_stmt_error(stmt.get()));

    std::cout << "User inserted successfully. ID: " << mysql_stmt_insert_id(stmt.get()) << '\n';

    return true;

  } catch (const std::exception &e) {
    std::cerr << "DB insert error: " << e.what() << '\n';
    return false;
  }
}

bool DBConnection::remove(uint32_t id) {
  try {
    if (!is_connected())
      reconnect();

    auto stmt = mysql_stmt_init(connection_.get());
    if (!stmt)
      throw std::runtime_error("mysql_stmt_init failed");

    MysqlStmtPtr statement(stmt);

    const std::string query = "DELETE FROM users WHERE id = ?";

    if (mysql_stmt_prepare(statement.get(), query.c_str(), query.size()) != 0)
      throw std::runtime_error(mysql_stmt_error(statement.get()));

    MYSQL_BIND bind{};
    bind.buffer_type = MYSQL_TYPE_LONG;
    bind.buffer = &id;
    bind.is_unsigned = true;

    if (mysql_stmt_bind_param(statement.get(), &bind) != 0)
      throw std::runtime_error(mysql_stmt_error(statement.get()));

    if (mysql_stmt_execute(statement.get()) != 0)
      throw std::runtime_error(mysql_stmt_error(statement.get()));

    return mysql_stmt_affected_rows(statement.get()) > 0;

  } catch (const std::exception &e) {
    std::cerr << "DB delete error: " << e.what() << '\n';
    return false;
  }
}

std::ostream &operator<<(std::ostream &os, const User &user) {
  os << "User {\n"
     << "    id: " << user.id << '\n'
     << "    name: " << user.name << '\n'
     << "    birthday: " << std::put_time(&user.birthday, "%Y-%m-%d") << '\n'
     << "    salary: " << user.salary << '\n'
     << "    is_active: " << std::boolalpha << user.is_active << std::noboolalpha << '\n'
     << "    created_at: " << std::put_time(&user.created_at, "%Y-%m-%d %H:%M:%S") << '\n'
     << "    updated_at: " << std::put_time(&user.updated_at, "%Y-%m-%d %H:%M:%S") << '\n'
     << '}';
  return os;
}

int main(int argc, char const *argv[]) {
  DBConfig config;
  DBConnection db(config);

  User user{};
  user.name = "reza";

  // 2000-03-04
  user.birthday.tm_year = 2000 - 1900;
  user.birthday.tm_mon = 3 - 1;
  user.birthday.tm_mday = 4;

  user.salary = 50000;
  user.is_active = true;

  if (!db.insert(user))
    return EXIT_FAILURE;

  user = db.select(1);
  std::cout << user << '\n';

  std::vector<User> users = db.all();
  for (const User &u : users) {
    std::cout << u << '\n';
  }

  std::cout << "Done\n";
  return EXIT_SUCCESS;
}
