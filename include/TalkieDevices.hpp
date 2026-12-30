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

#include "TalkieMessage.hpp"
#include "JsonTalkie/TalkieSender.hpp"


#include <cstdint>
#include <iostream>
#include <vector>
#include <array>
#include <list>
#include <unordered_set>
#include <string>
#include <unordered_map>


class TalkiePin;


class TalkieDevices {
    private:
        const std::vector<std::string> devices;	// Has to retain order
        TalkieSender* talkie_sender = nullptr;	// Just a shared reference to the single UDP sender
        const bool verbose;
    
    public:
        TalkieDevices(std::vector<std::string> devices, bool verbose = false)
                    : devices(devices), verbose(verbose) { }
    
        // Move constructor
        TalkieDevices(TalkieDevices &&other) noexcept : 
                devices(std::move(other.devices)), verbose(other.verbose)
                { }
    
        // Delete the copy constructor and copy assignment operator
        TalkieDevices(const TalkieDevices &) = delete;
        TalkieDevices &operator=(const TalkieDevices &) = delete;


		const std::vector<std::string>& getDevices() const {
			return devices;
		}


		void setTalkieSender(TalkieSender* talkie_sender) {
			this->talkie_sender = talkie_sender;
		}

		
        void sendMessage(const TalkieMessage& message) {
			// std::cout << "\t\tAction: " << message.action << ", Value: " << message.value << std::endl;
			if (talkie_sender != nullptr) {
				talkie_sender->sendTalkieMessage(devices, message);
			}
		}
    };


#endif // TALKIE_DEVICE_HPP