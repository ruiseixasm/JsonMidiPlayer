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

#ifndef TALKIE_MESSAGE_HPP
#define TALKIE_MESSAGE_HPP

#include <cstdint>
#include <iostream>
#include <vector>
#include <array>
#include <list>
#include <unordered_set>
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>    // Include the JSON library


struct TalkieMessage {
	std::string action;
	int value = 0;

	unsigned char setTalkieMessage(const nlohmann::json& json_talkie_message) {

		if (json_talkie_message["message"] == "on") {
			action = json_talkie_message["action"];
			value = json_talkie_message["value"];
		} else {
			value = -1;
			return 0xFE;	
		}
		return 0xFF;				
	}
};


#endif // TALKIE_MESSAGE_HPP