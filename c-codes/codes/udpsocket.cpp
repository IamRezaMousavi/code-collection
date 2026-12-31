#include <cstdint>
#include <string>
#include <vector>

class UdpSocket {
public:
  explicit UdpSocket(uint16_t localPort);
  UdpSocket(const std::string &remoteIp, uint16_t remotePort);

  ~UdpSocket();

  UdpSocket(const UdpSocket &) = delete;
  UdpSocket &operator=(const UdpSocket &) = delete;

  void close();

  std::string ip() const;
  uint16_t port() const;

  struct RecvResult {
    std::vector<uint8_t> data;
    std::string remoteIp;
    uint16_t remotePort = 0;
    bool success = false;
    bool timedOut = false;
    int error = 0;
  };

  RecvResult recv(int timeoutMs = 0);
  RecvResult tryRecv();

  bool send(const std::vector<uint8_t> &data);
  bool send(const std::string &data);

  bool sendto(const std::vector<uint8_t> &data, const std::string &ip, uint16_t port);
  bool sendto(const std::string &data, const std::string &ip, uint16_t port);

private:
  void createSocket();

  void doBind(uint16_t port);
  void doConnect(const std::string &ip, uint16_t port);

  void initServer(uint16_t port);
  void initClient(const std::string &remoteIp, uint16_t remotePort);

  int sock_ = -1;
  uint16_t port_ = 0;
  std::string ip_;
};

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <poll.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>

constexpr std::uint16_t MAX_UDP_LEN = std::numeric_limits<uint16_t>::max(); // 65535 (RFC 768)

UdpSocket::UdpSocket(uint16_t port) {
  ip_ = "0.0.0.0";
  port_ = port;
  initServer(port);
}

UdpSocket::UdpSocket(const std::string &remoteIp, uint16_t remotePort) {
  ip_ = remoteIp;
  port_ = remotePort;
  initClient(remoteIp, remotePort);
}

UdpSocket::~UdpSocket() {
  close();
}

void UdpSocket::close() {
  if (sock_ >= 0) {
    ::close(sock_);
    sock_ = -1;
  }
}

std::string UdpSocket::ip() const {
  return ip_;
}

uint16_t UdpSocket::port() const {
  return port_;
}

static std::string convertIp(const sockaddr_in &addr) {
  char ip[INET_ADDRSTRLEN];
  ::inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));
  return ip;
}

UdpSocket::RecvResult UdpSocket::recv(int timeoutMs) {
  RecvResult result;

  if (sock_ < 0) {
    result.error = EBADF;
    return result;
  }

  if (timeoutMs != 0) {
    pollfd pfd{};
    pfd.fd = sock_;
    pfd.events = POLLIN;

    int ret = ::poll(&pfd, 1, timeoutMs);
    if (ret < 0) {
      result.error = errno;
      return result;
    }
    if (ret == 0) {
      result.timedOut = true;
      return result;
    }
    if (pfd.revents & (POLLERR | POLLNVAL | POLLHUP)) {
      result.error = EIO;
      return result;
    }
  }

  sockaddr_in peer{};
  socklen_t peerLen = sizeof(peer);
  std::vector<uint8_t> buffer(MAX_UDP_LEN);

  ssize_t n = ::recvfrom(sock_, buffer.data(), buffer.size(), 0, reinterpret_cast<sockaddr *>(&peer), &peerLen);

  if (n < 0) {
    result.error = errno;
    return result;
  }

  result.data.assign(buffer.begin(), buffer.begin() + n);
  result.remoteIp = convertIp(peer);
  result.remotePort = ntohs(peer.sin_port);
  result.success = true;
  return result;
}

UdpSocket::RecvResult UdpSocket::tryRecv() {
  return recv(0);
}

bool UdpSocket::send(const std::vector<uint8_t> &data) {
  if (data.empty() || sock_ < 0)
    return false;

  while (true) {
    ssize_t n = ::send(sock_, data.data(), data.size(), 0);

    if (n == static_cast<ssize_t>(data.size()))
      return true;

    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      pollfd pfd{};
      pfd.fd = sock_;
      pfd.events = POLLOUT;

      int ret = ::poll(&pfd, 1, -1); // until die
      if (ret <= 0)
        return false;
    } else if (errno == ECONNREFUSED) {
      return false;
    } else {
      std::cerr << "send error: " << strerror(errno) << std::endl;
      return false; // real error
    }
  }
}

bool UdpSocket::send(const std::string &data) {
  std::vector<uint8_t> d(data.begin(), data.end());
  return send(d);
}

bool UdpSocket::sendto(const std::vector<uint8_t> &data, const std::string &ip, uint16_t port) {
  if (data.empty() || sock_ < 0)
    return false;

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0)
    return false;

  while (true) {
    ssize_t n = ::sendto(sock_, data.data(), data.size(), 0, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr));

    if (n == static_cast<ssize_t>(data.size()))
      return true;

    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      pollfd pfd{};
      pfd.fd = sock_;
      pfd.events = POLLOUT;

      int ret = ::poll(&pfd, 1, -1);
      if (ret <= 0)
        return false;
    } else {
      std::cerr << "send error: " << strerror(errno) << std::endl;
      return false;
    }
  }
}

bool UdpSocket::sendto(const std::string &data, const std::string &ip, uint16_t port) {
  std::vector<uint8_t> d(data.begin(), data.end());
  return sendto(d, ip, port);
}

void UdpSocket::createSocket() {
  sock_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
  if (sock_ < 0)
    throw std::runtime_error("socket() failed: " + std::string(strerror(errno)));

  int yes = 1;
  setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
}

void UdpSocket::doBind(uint16_t port) {
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = INADDR_ANY; // 0.0.0.0

  if (::bind(sock_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
    ::close(sock_);
    sock_ = -1;
    throw std::runtime_error("bind() failed: " + std::string(strerror(errno)));
  }

  socklen_t len = sizeof(addr);
  getsockname(sock_, reinterpret_cast<sockaddr *>(&addr), &len);
}

void UdpSocket::doConnect(const std::string &ip, uint16_t port) {
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0) {
    ::close(sock_);
    sock_ = -1;
    throw std::runtime_error("invalid remote address");
  }

  if (::connect(sock_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
    ::close(sock_);
    sock_ = -1;
    throw std::runtime_error("connect() failed: " + std::string(strerror(errno)));
  }
}

void UdpSocket::initServer(uint16_t port) {
  createSocket();
  doBind(port);
}

void UdpSocket::initClient(const std::string &remoteIp, uint16_t remotePort) {
  createSocket();
  doConnect(remoteIp, remotePort);
}

int main(int argc, char const *argv[]) {
  uint16_t listen_port = 8005;
  UdpSocket server(listen_port);
  std::cout << "UDP server is running on port " << server.port() << "...\n";

  std::string dest_ip = "127.0.0.1";
  uint16_t dest_port = 6005;
  UdpSocket client(dest_ip, dest_port);
  std::cout << "UDP client connect to " << client.ip() << ":" << client.port() << '\n';

  std::cout << "wating for recv data...\n";
  auto res = server.recv(10000);
  if (!res.success) {
    std::cerr << "recv failed: " << strerror(res.error) << " (" << res.error << ")\n";
    return EXIT_FAILURE;
  }

  if (!res.success) {
    if (res.timedOut) {
      std::cout << "timeout\n";
      return EXIT_FAILURE;
    }

    std::cerr << "recv failed: " << strerror(res.error) << " (" << res.error << ")\n";
    return EXIT_FAILURE;
  }

  client.send(res.data);
  std::cout << "data sended!\n";

  return EXIT_SUCCESS;
}
