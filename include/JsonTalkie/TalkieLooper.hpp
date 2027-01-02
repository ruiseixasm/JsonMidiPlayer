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

#ifndef TALKIE_LOOPER_HPP
#define TALKIE_LOOPER_HPP

#include "TalkieCodes.hpp"
#include "JsonMessage.hpp"
#include "TalkieMessage.hpp"
#include "TalkieSocket.hpp"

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


class TalkieLooper {
private:
    const std::string _device_name;

    // JsonTalkie components
    // JsonTalker
    // BroadcastSocket implementations
    // MessageRepeater

    std::thread _thread;
    std::atomic<bool> _running{ false };

    void run();

public:
    TalkieLooper(const std::string& device_name);
    ~TalkieLooper();

    TalkieLooper(const TalkieLooper&) = delete;
    TalkieLooper& operator=(const TalkieLooper&) = delete;

    void start();
    void stop();

    void sendTalkieMessage(
        const std::vector<std::string>& devices,
        const TalkieMessage& message
    );
};


#endif // TALKIE_LOOPER_HPP