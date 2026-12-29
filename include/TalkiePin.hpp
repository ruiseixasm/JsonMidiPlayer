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
#include "TalkieDevice.hpp"
#include "PlayerPin.hpp"



class TalkiePin : public PlayerPin {

private:
    TalkieDevice * const talkie_device = nullptr;
    std::vector<unsigned char> talkie_message;  // Replaces talkie_message[3]

	// Links to the respective Note Off and note status as removed or not
	TalkiePin* toggle_off_pin = nullptr;

public:
    // Pin DEFAULT constructor, no arguments,
    // needed for emplace and insert of the std::unordered_map inside TalkieDevice class !!
	TalkiePin()
		: PlayerPin(0.0, 0, 0.0, 0xFF),
		talkie_device(nullptr),
		talkie_message()
	{}


    // Pin constructor from position_beats (num, den)
    TalkiePin(uint32_t num, uint32_t den, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : PlayerPin(getTicksFromBeats(num, den), priority),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message)
        { }


    // Pin constructor from ticks
    TalkiePin(uint32_t ticks, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : PlayerPin(ticks, priority),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message)
        { }


    // Pin constructor from time_ms without ticks set
    TalkiePin(double time_ms, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : PlayerPin(time_ms, priority),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message)
        { }


    // Pin copy constructor
	TalkiePin(const TalkiePin& other)
		: PlayerPin(other),
		talkie_device(other.talkie_device),             // Copy the pointer to the TalkieDevice
		talkie_message(other.talkie_message),           // Copy the talkie_message vector
		toggle_off_pin(other.toggle_off_pin)
	{ }
	

    TalkieDevice *getTalkieDevice() const {
        return talkie_device;
    }


    void pluckTooth() {
		if (talkie_device != nullptr)
			talkie_device->sendMessage(&talkie_message);
	}


    std::vector<unsigned char> getMessage() const {
        return this->talkie_message; // Returns a copy
    }


    void setStatusByte(unsigned char status_byte) {
        this->talkie_message[0] = status_byte;
    }

    unsigned char getStatusByte() const {
        return this->talkie_message[0];
    }


    void setDataByte(int nth_byte, unsigned char data_byte) {
        this->talkie_message[nth_byte] = data_byte;
    }

    unsigned char getDataByte(int nth_byte = 1) const {
        return this->talkie_message[nth_byte];
    }


    unsigned char getChannel() const {
        return this->talkie_message[0] & 0x0F;
    }


    unsigned char getAction() const {
        return this->talkie_message[0] & 0xF0;
    }


    TalkieDevice * const getDevice() const {
        return this->talkie_device;
    }

	
	void setNoteOffPin(TalkiePin* toggle_off_pin) {
		if (this->toggle_off_pin == nullptr) {
			this->toggle_off_pin = toggle_off_pin;
		}
	}

	TalkiePin* getNoteOffPin() {
		return toggle_off_pin;
	}


};



#endif // TALKIE_PIN_HPP