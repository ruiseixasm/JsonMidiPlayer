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

#ifndef TALKIE_RECEIVER_HPP
#define TALKIE_RECEIVER_HPP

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



class TalkieReceiver {
	

private:

	std::string _from = "JMP";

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
            sendMessage(pending.to, pending.message);
        }
    }


	bool transmitUDPMessage(JsonMessage &json_message) {

		if (json_message._insert_checksum()) {
			
			char message_payload[TALKIE_BUFFER_SIZE] = {};
			json_message.serialize_json(message_payload, TALKIE_BUFFER_SIZE);
			std::cout << "Payload transmitted: " << message_payload << std::endl;
			return true;
		}
		return false;
	}


    void sendMessage(
        const std::vector<std::string>& devices,
        const TalkieMessage& message
    ) {

        std::cout << "\t\t\tSending UDP message" << std::endl;

		JsonMessage json_message(BroadcastValue::TALKIE_BC_REMOTE, MessageValue::TALKIE_MSG_CALL);
		json_message.set_from_name(_from.c_str());

		if (message.action_index < 0) {
			json_message.set_action_name(message.action.c_str());
		} else {	// Action by index
			json_message.set_action_index(message.action_index);
		}
		json_message.set_nth_value_number(0, message.message_type);
		if (message.message_type != MessageType::TALKIE_MT_OFF) {
			json_message.set_nth_value_number(1, message.channel_0);
			json_message.set_nth_value_number(2, message.value);
		}
		json_message.set_identity();

		for (auto &to : devices) {
			int to_channel;
			if (setNumber(to, to_channel)) {

				json_message.set_to_channel(to_channel);
				transmitUDPMessage(json_message);
			} else {

				json_message.set_to_name(to.c_str());
				transmitUDPMessage(json_message);
			}
		}
    }


public:

    TalkieReceiver() = default;

    ~TalkieReceiver() {
        stop();
    }


	void setFrom(const std::string& from) {
		_from = from;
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


#endif // TALKIE_RECEIVER_HPP