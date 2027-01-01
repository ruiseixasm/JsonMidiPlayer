/*
JsonMidiPlayer - Json Midi Player is intended to be used
in conjugation with the Json Midi Creator to Play its composed Elements
Original Copyright (c) 2024 Rui Seixas Monteiro. All right reserved.
This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.
This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Lesser General Public License for more details.
https://github.com/ruiseixasm/JsonMidiCreator
https://github.com/ruiseixasm/JsonMidiPlayer
*/

#ifndef TALKIE_SOCKET_HPP
#define TALKIE_SOCKET_HPP

#include <chrono>
#include <cstdint>
#include <charconv>
#include <string>
#include <system_error>


#include <iostream>
#include <string>
#include <array>
#include <vector>
#include <list>
#include <algorithm>
#include <cmath>                // For std::round
#include <cstdlib>
#include <thread>               // Include for std::this_thread::sleep_for
#include <chrono>               // Include for std::chrono::seconds
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <iomanip>              // For std::fixed and std::setprecision
// Needed for UDP sockets
#include <cstring>



// Windows Winsock headers need to be included in the wrong order.

// Windows has two networking headers:
// - winsock.h — the older Winsock 1 API.
// - winsock2.h — the newer Winsock 2 API.

// Include winsock2.h before any header that might indirectly include winsock.h.

// #include <winsock2.h>
// #include <ws2tcpip.h>
// #include <windows.h>

// If another header is bringing in the old Winsock header,
// 	the correct fix is to identify that include and prevent it from being included before winsock2.h.

// error C2011: 'sockaddr': redefinição do tipo 'struct'


#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <Windows.h>

    #pragma comment(lib, "ws2_32.lib")

    #define close closesocket
#else
    #include <pthread.h>
    #include <time.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif


class TalkieSocket {

private:
    const bool verbose;
    int sockfd = -1;  // ONE socket for everything
    bool socket_initialized = false;
    static struct sockaddr_in server_addr;
    std::vector<std::pair<std::string, std::string>> received_messages;
    unsigned int total_updates = 0;
    
public:
    TalkieSocket(bool verbose = false) : verbose(verbose) { }
    ~TalkieSocket() { closeSocket(); }
    
    // Explicitly delete copy assignment
    TalkieSocket& operator=(const TalkieSocket&) = delete;
    // Use this class as non-copyable but movable
    TalkieSocket(TalkieSocket&&) = default;             // Move constructor OK
    TalkieSocket& operator=(TalkieSocket&&) = default;  // Move assignment OK


    bool initialize();
    bool sendToDevice(const std::string& ip, int port, const std::string& message);
    bool sendBroadcast(int port, const std::string& message);
    bool hasMessages();
    std::vector<std::pair<std::string, std::string>> receiveMessages();
    bool updateAddresses();
    unsigned int totalUpdates() const { return total_updates; }
    void closeSocket();
};



#endif // TALKIE_SOCKET_HPP