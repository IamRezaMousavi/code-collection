#ifndef STRCRYPT_HPP
#define STRCRYPT_HPP

#include <cstddef>
#include <cstdint>
#include <string>

namespace strcrypt {

#if __cplusplus >= 201402L

// C++14 and later

template <std::size_t N>
class encrypted_string {
public:
  constexpr encrypted_string(const char (&str)[N], std::uint8_t key) : data_{}, key_(key) {
    for (std::size_t i = 0; i < N - 1; ++i) {
      data_[i] = crypt_char(str[i], key, i);
    }

    data_[N - 1] = '\0';
  }

  std::string decrypt() const {
    std::string result;
    result.reserve(N - 1);

    for (std::size_t i = 0; i < N - 1; ++i) {
      result.push_back(crypt_char(data_[i], key_, i));
    }

    return result;
  }

private:
  static constexpr char crypt_char(char value, std::uint8_t key, std::size_t index) {
    return static_cast<char>(static_cast<std::uint8_t>(value) ^ static_cast<std::uint8_t>(key + index * 17));
  }

private:
  char data_[N];
  std::uint8_t key_;
};

#else

// C++11

template <std::size_t... Indices>
struct index_sequence {};

template <typename Left, typename Right>
struct concat_sequence;

template <std::size_t... Left, std::size_t... Right>
struct concat_sequence<index_sequence<Left...>, index_sequence<Right...>> {
  typedef index_sequence<Left..., (Right + sizeof...(Left))...> type;
};

template <std::size_t N>
struct make_index_sequence {
private:
  static const std::size_t half = N / 2;

  typedef typename make_index_sequence<half>::type left;
  typedef typename make_index_sequence<N - half>::type right;

public:
  typedef typename concat_sequence<left, right>::type type;
};

template <>
struct make_index_sequence<0> {
  typedef index_sequence<> type;
};

template <>
struct make_index_sequence<1> {
  typedef index_sequence<0> type;
};

template <std::size_t N>
class encrypted_string {
private:
  static constexpr char encrypt_char(char value, std::uint8_t key, std::size_t index) {
    return static_cast<char>(static_cast<std::uint8_t>(value) ^ static_cast<std::uint8_t>(key + index * 17));
  }

  template <std::size_t... Indices>
  constexpr encrypted_string(const char (&str)[N], std::uint8_t key, index_sequence<Indices...>)
      : data_{encrypt_char(str[Indices], key, Indices)..., '\0'}, key_(key) {}

public:
  constexpr encrypted_string(const char (&str)[N], std::uint8_t key)
      : encrypted_string(str, key, typename make_index_sequence<N - 1>::type()) {}

  std::string decrypt() const {
    std::string result;
    result.reserve(N - 1);

    for (std::size_t i = 0; i < N - 1; ++i) {
      result.push_back(encrypt_char(data_[i], key_, i));
    }

    return result;
  }

private:
  char data_[N];
  std::uint8_t key_;
};

#endif

template <std::size_t N>
constexpr encrypted_string<N> make_encrypted(const char (&str)[N], std::uint8_t key) {
  return encrypted_string<N>(str, key);
}

} // namespace strcrypt

#define STRCRYPT(str) (::strcrypt::make_encrypted(str, static_cast<std::uint8_t>(__LINE__ * 31 + 17)))

#endif // STRCRYPT_HPP

#include <iostream>

int main() {
  constexpr auto secret = STRCRYPT("Hello World!");
  std::cout << secret.decrypt() << '\n';

  constexpr auto q = STRCRYPT("SELECT * FROM interfaces WHERE id = ? AND mtu = ?");
  std::cout << q.decrypt() << '\n';

  constexpr auto k = STRCRYPT(R"(-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQC8SKXOiigD02mT
TKDhCqV2L/0FobaEfa++9jNBO4EbYMK5/nfz56zpP56XrWXYxMUnPpQJ2V+R3GHG
wXC897nd1NJpqFTe0VKhU1atwsWpr0cfrWN3T35jnk5NeFWdjGMyQmZbdsqjadhZ
XNsN50gZr3w9ZMABxGEXRuUuSSARNRZN8n0VTVRUYnN3KbaIzm4iVYP+dkJD2HAH
o5Ysxv95bgIcjBnY+EjfA0mswj1aw3XpAfQhI5z4aobS8QUxSYaLiMQXyDOGYdkT
/KbCJ6/Vx4imGj1HAZ4PCgeT9IViMg26rQIhG83KTiIU9f6+AVher6fYUcANN5yV
Y/9NCNpfAgMBAAECggEATVr1kDlPvl6mAggaEstKdpe5tw4dDCsNQQIqxbK6VPK4
nizPwIwfDMeAE2YAsYIKVBjQPompy6YFH+EKvgBzQxH0jsdDczYB4lj4hDRA/HmQ
WZHlizfEQA5isk5tsmhiutvv7MUN9PyAEBrnvrsWcsMX4qtZfYBeuW79qroNbDO0
eEqrJWrhCTxj4fb7axeIz60XAeIQ8DQAPjhfHlVrzJeWEYq2ncKpbHiy98q5ejPK
Yh1TKT0MTMh4inQx8g7Kb5MCcWBOO6xUSbOpuG+XdmA6f0YMex6y0O6ER7NS/AQ7
6kYigdn+KjyQsigAvUKEtQj5SJD65MxIZ1n0Th6fFQKBgQDd6A6XylE/O0Qf0mdQ
pOBb/xtQeufYk54I2wGSF/G5LbF9JA9Qk4+hMGQZfS+FAIezuhWlqvaHXHMXPcGC
8dDY2bdvg2B4Oy2VywImvT/rOls2Cm1hicpUpkCdt34cBARx+7HkuNwKUKsRrHTq
hIpnIUj6+z5BM3ho0bZCa6FNuwKBgQDZNifJPoxhpzUMjkeXu91qDHeBVu0neCb3
CwH7zY7iCW943IIgx8fdD9nv3cCtiIw3fYpXU7QyvNxUv3lBnyBT/s6T5vVVcBRI
tETQKKRSO/9EARWGwLfFFtYrvY6Fep0YtLKmLjulhg5+DwBeif4V2BNcYWDWHodd
wQDrWUdJrQKBgCykAkuG59FQmuPL7/zJLllTeKs4DmwDRkeBx08cggQ+rPX/yxTq
mnpSwdBe3rBi6um9BZ3ORsn0TzLduZAeFWWKZtyIEWAeh40aydQBPlqT4sV8U4TL
s2hUCauwvi3koQBNIfxhM+LfV4q2ps6G21Dj4UqcQGndcNulVIUIIesBAoGBAI4J
KrUfEJ8evsLKGyiucVfSdSb/l66SlDBBY3er8D4A24LV9sXGvfvhTKrcgA052C7F
CfyWwKPY+d71Ii52BqbGXYE7qrvGwYzVTJYtrV4U25Q1fUUTqlfX2g7aMmM4TZgF
OTkPzHMtmTZ3Ss+HPr48AFUNXExHxE7bUWWUiNg1AoGBAL4YT3IWXzVUm/rmb2FH
odCyyKvGjIP6QhkxYkPvxX4wLr3hXfUMLr0GUhf7X3GbYYpbTxjlwXhOxebfnu3C
A58EzMirDLeYcl3+LwGKDw/2Uw2MypOjgBF08Yu2EaEBHGGfSMB8pKkh4DSHTdHx
S2ntsMTv07Xtjx8U9seG1120
-----END PRIVATE KEY-----)");
  std::cout << k.decrypt() << '\n';

  return 0;
}
