/**
 * @file    S_BroadcastSocket_Ethernet.hpp
 * @author  Rui Seixas Monteiro
 * @brief   A Broadcast Socket for Windows or Linux.
 *
 * @see https://github.com/ruiseixasm/JsonMidiPlayer
 * 
 * Created: 2027-01-02
 */

#ifndef BROADCAST_SOCKET_ETHERNET_HPP
#define BROADCAST_SOCKET_ETHERNET_HPP


#include "BroadcastSocket.h"

#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>

#ifdef _WIN32

    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    #include <winsock2.h>
    #include <ws2tcpip.h>

    #pragma comment(lib, "ws2_32.lib")

    using SocketHandle = SOCKET;
    constexpr SocketHandle INVALID_SOCKET_HANDLE = INVALID_SOCKET;

#else

    #include <sys/types.h>
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <fcntl.h>
    #include <unistd.h>
    #include <cerrno>

    using SocketHandle = int;
    constexpr SocketHandle INVALID_SOCKET_HANDLE = -1;

#endif


class EthernetSocket : public BroadcastSocket {
protected:

    SocketHandle _socket = INVALID_SOCKET_HANDLE;

    uint16_t _port = 5005;

    sockaddr_in _last_sender{};
    bool _has_last_sender = false;

#ifdef _WIN32
    bool _winsock_started = false;
#endif

    static void closeSocket(SocketHandle socket) {
#ifdef _WIN32
        closesocket(socket);
#else
        close(socket);
#endif
    }

    bool initializeSocket() {

#ifdef _WIN32

        WSADATA data{};

        if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
            return false;

        _winsock_started = true;

#endif

        _socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

        if (_socket == INVALID_SOCKET_HANDLE)
            return false;

        int enabled = 1;

        if (setsockopt(
            _socket,
            SOL_SOCKET,
            SO_BROADCAST,
            reinterpret_cast<const char*>(&enabled),
            sizeof(enabled)
        ) < 0) {
            closeSocket(_socket);
            _socket = INVALID_SOCKET_HANDLE;
            return false;
        }

        sockaddr_in local_address{};

        local_address.sin_family = AF_INET;
        local_address.sin_addr.s_addr = htonl(INADDR_ANY);
        local_address.sin_port = htons(_port);

        if (bind(
            _socket,
            reinterpret_cast<sockaddr*>(&local_address),
            sizeof(local_address)
        ) < 0) {
            closeSocket(_socket);
            _socket = INVALID_SOCKET_HANDLE;
            return false;
        }

#ifdef _WIN32

        u_long non_blocking = 1;

        if (ioctlsocket(_socket, FIONBIO, &non_blocking) != 0)
            return false;

#else

        int flags = fcntl(_socket, F_GETFL, 0);

        if (flags < 0 || fcntl(_socket, F_SETFL, flags | O_NONBLOCK) < 0)
            return false;

#endif

        return true;
    }

public:

    explicit EthernetSocket(uint16_t port = 5005)
        : _port(port) {

        if (!initializeSocket())
            throw std::runtime_error("Failed to initialize Ethernet UDP socket");
    }

    EthernetSocket(const EthernetSocket&) = delete;
    EthernetSocket& operator=(const EthernetSocket&) = delete;

    virtual ~EthernetSocket() {

        if (_socket != INVALID_SOCKET_HANDLE)
            closeSocket(_socket);

#ifdef _WIN32

        if (_winsock_started)
            WSACleanup();

#endif
    }

    bool isOpen() const {
        return _socket != INVALID_SOCKET_HANDLE;
    }

    bool sendBroadcast(const void* data, size_t size) const {

        if (!isOpen())
            return false;

        sockaddr_in destination{};

        destination.sin_family = AF_INET;
        destination.sin_port = htons(_port);
        destination.sin_addr.s_addr = htonl(INADDR_BROADCAST);

        return sendto(
            _socket,
            static_cast<const char*>(data),
            static_cast<int>(size),
            0,
            reinterpret_cast<const sockaddr*>(&destination),
            sizeof(destination)
        ) == static_cast<int>(size);
    }

    bool sendDirect(const void* data, size_t size) const {

        if (!isOpen() || !_has_last_sender)
            return false;

        return sendto(
            _socket,
            static_cast<const char*>(data),
            static_cast<int>(size),
            0,
            reinterpret_cast<const sockaddr*>(&_last_sender),
            sizeof(_last_sender)
        ) == static_cast<int>(size);
    }

    bool sendTo(
        const std::string& ip,
        const void* data,
        size_t size
    ) const {

        if (!isOpen())
            return false;

        sockaddr_in destination{};

        destination.sin_family = AF_INET;
        destination.sin_port = htons(_port);

        if (inet_pton(AF_INET, ip.c_str(), &destination.sin_addr) != 1)
            return false;

        return sendto(
            _socket,
            static_cast<const char*>(data),
            static_cast<int>(size),
            0,
            reinterpret_cast<const sockaddr*>(&destination),
            sizeof(destination)
        ) == static_cast<int>(size);
    }

    int receive(void* buffer, size_t capacity) {

        if (!isOpen())
            return -1;

        sockaddr_in sender{};

#ifdef _WIN32
        int sender_length = sizeof(sender);
#else
        socklen_t sender_length = sizeof(sender);
#endif

        int received = recvfrom(
            _socket,
            static_cast<char*>(buffer),
            static_cast<int>(capacity),
            0,
            reinterpret_cast<sockaddr*>(&sender),
            &sender_length
        );

        if (received >= 0) {
            _last_sender = sender;
            _has_last_sender = true;
        }

        return received;
    }

    std::string lastSenderIP() const {

        if (!_has_last_sender)
            return {};

        char address[INET_ADDRSTRLEN]{};

        inet_ntop(
            AF_INET,
            &_last_sender.sin_addr,
            address,
            sizeof(address)
        );

        return address;
    }

    void clearLastSender() {
        _has_last_sender = false;
        _last_sender = {};
    }
};

#endif // BROADCAST_SOCKET_ETHERNET_HPP
