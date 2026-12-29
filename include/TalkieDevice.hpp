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

#ifndef TALKIE_DEVICE_HPP
#define TALKIE_DEVICE_HPP

#include <cstdint>
#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>


struct TalkieMessage {
	int action_id 	= -1;
	std::string action;
	int value		= 0;
	int channel_0 	= 0;
};


class TalkiePin;


class TalkieDevice {
    private:
        const std::string to;
        const bool verbose;
        bool online = false;
    
    public:
        TalkieDevice(std::string device_name, bool verbose = false)
                    : to(device_name), verbose(verbose) { }
    
        // Move constructor
        TalkieDevice(TalkieDevice &&other) noexcept : 
                to(std::move(other.to)), verbose(other.verbose),
                online(other.online) { }
    
        // Delete the copy constructor and copy assignment operator
        TalkieDevice(const TalkieDevice &) = delete;
        TalkieDevice &operator=(const TalkieDevice &) = delete;


        void sendMessage(const TalkieMessage& message) {
			if (message.action_id < 0) {
				std::cout << "\t\tAction: " << message.action << ", Value: " << message.value << std::endl;
			} else {
				std::cout << "\t\tAction: " << message.action_id << ", Value: " << message.value << std::endl;
			}
			// if (opened_port) {
			// 	midiOut.sendMessage(midi_message);
			// }
		}
    };


#endif // TALKIE_DEVICE_HPP