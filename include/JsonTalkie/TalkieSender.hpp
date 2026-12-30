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

#ifndef TALKIE_SENDER_HPP
#define TALKIE_SENDER_HPP

#include "TalkieCodes.hpp"
#include "JsonMessage.hpp"
#include "TalkieMessage.hpp"

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <cstdint>
#include <vector>
#include <array>
#include <list>
#include <unordered_set>
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>    // Include the JSON library


class TalkieSender {
	

private:

    struct PendingMessage {
        std::vector<std::string> to;
        TalkieMessage message;
    };

    std::queue<PendingMessage> _messages;

    std::mutex _mutex;
    std::condition_variable _condition;

    std::thread _thread;

    bool _stopping = false;


    // Worker thread
    void processMessages() {

        while (true) {

            PendingMessage pending;

            {
                std::unique_lock<std::mutex> lock(_mutex);

                _condition.wait(lock, [this]() {
                    return _stopping || !_messages.empty();
                });

                if (_stopping && _messages.empty())
                    return;

                pending = std::move(_messages.front());
                _messages.pop();
            }

            // Actual UDP transmission
            sendUDPMessage(pending.to, pending.message);
        }
    }


    void sendUDPMessage(
        const std::vector<std::string>& to,
        const TalkieMessage& message
    ) {

        std::cout << "\t\t\tSending UDP message" << std::endl;

        // Actual UDP implementation goes here
    }


public:

    TalkieSender() = default;

    ~TalkieSender() {
        stop();
    }


    void start() {

        _thread = std::thread([this]() {
            processMessages();
        });
    }


    void sendTalkieMessage(
        const std::vector<std::string>& to,
        const TalkieMessage& message
    ) {

        {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_stopping)
                return;

            _messages.push({to, message});
        }

        _condition.notify_one();
    }


    void stop() {

        {
            std::lock_guard<std::mutex> lock(_mutex);
            _stopping = true;
        }

        _condition.notify_one();

        if (_thread.joinable())
            _thread.join();
    }
};


#endif // TALKIE_SENDER_HPP