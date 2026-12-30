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

#ifndef TALKIE_PIN_HPP
#define TALKIE_PIN_HPP

#include "JsonMidiPlayer_constants.hpp"
#include "TalkieDevices.hpp"
#include "PlayerPin.hpp"



class TalkiePin : public PlayerPin {

private:
    TalkieDevices * const talkie_device = nullptr;
	TalkieMessage talkie_message;

	// Links to the respective Note Off and note status as removed or not
	TalkiePin* toggle_off_pin = nullptr;

public:
    // Pin DEFAULT constructor, no arguments,
    // needed for emplace and insert of the std::unordered_map inside TalkieDevices class !!
	TalkiePin()
		: PlayerPin(0.0, 0, 0.0, 0xFF)
	{}


    // Pin constructor from position_beats (num, den)
    TalkiePin(uint32_t num, uint32_t den, TalkieDevices* talkie_device,
        const TalkieMessage& json_talkie_message, const unsigned char priority = 0xFF)
            : PlayerPin(getTicksFromBeats(num, den), priority),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message)
        { }


    // Pin copy constructor
	TalkiePin(const TalkiePin& other)
		: PlayerPin(other),
		talkie_device(other.talkie_device),     // Copy the pointer to the TalkieDevices
		talkie_message(other.talkie_message), 	// Copy the talkie_message vector
		toggle_off_pin(other.toggle_off_pin)
	{ }
	

    TalkieDevices *getTalkieDevice() const {
        return talkie_device;
    }


    void pluckTooth() {
		if (talkie_device != nullptr) {
			talkie_device->sendMessage(talkie_message);
		}
	}


    TalkieMessage getMessage() const {
        return this->talkie_message; // Returns a copy
    }


    int getChannel() const {
        return this->talkie_message.channel_0;
    }


    int getActionId() const {
        return this->talkie_message.action_id;
    }


    std::string getAction() const {
        return this->talkie_message.action;
    }


    TalkieDevices * const getDevice() const {
        return this->talkie_device;
    }

	
	void setToggleOffPin(TalkiePin* toggle_off_pin) {
		if (this->toggle_off_pin == nullptr) {
			this->toggle_off_pin = toggle_off_pin;
		}
	}

	TalkiePin* getToggleOffPin() {
		return toggle_off_pin;
	}
};



#endif // TALKIE_PIN_HPP