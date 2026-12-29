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



class TalkiePin {

private:
	bool mtc_pin = false;	// By default it isn't an MPC pin (without a tick)
    double time_ms = 0.0;   // Set afterwards based on the _position_beat
    uint32_t _ticks = 0;
    const unsigned char priority;
    TalkieDevice * const talkie_device = nullptr;
    std::vector<unsigned char> talkie_message;  // Replaces talkie_message[3]
    // Auxiliary variable for the final loops playing!!
    double delay_time_ms = 0.0;

	// Links to the respective Note Off and note status as removed or not
	TalkiePin* note_off_pin = nullptr;
	bool removed_note = false;

public:
    // Pin DEFAULT constructor, no arguments,
    // needed for emplace and insert of the std::unordered_map inside TalkieDevice class !!
    TalkiePin()
        : time_ms(0.0),                 // Default to 0.0
        _ticks(0),                    	// Default to 0
        priority(0),                    // Default to 0
        talkie_device(nullptr),           // Default to nullptr
        talkie_message(),                 // Default to an empty vector
        delay_time_ms(0.0)             // Default to 0.0
    { }


    // Pin constructor from position_beats (num, den)
    TalkiePin(uint32_t num, uint32_t den, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : _ticks(getTicksFromBeats(num, den)),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message),    // Directly initialize talkie_message
            priority(priority)
        { }


    // Pin constructor from ticks
    TalkiePin(uint32_t ticks, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : _ticks(ticks),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message),    // Directly initialize talkie_message
            priority(priority)
        { }


    // Pin constructor from time_ms without ticks set
    TalkiePin(double time_ms, TalkieDevice* talkie_device,
        const std::vector<unsigned char>& json_talkie_message, const unsigned char priority = 0xFF)
            : mtc_pin(true),	// If set by `time_ms`, then it is an MPC pin
			time_ms(time_ms),
            talkie_device(talkie_device),
            talkie_message(json_talkie_message),    // Directly initialize talkie_message
            priority(priority)
        { }


    // Pin copy constructor
    TalkiePin(const TalkiePin& other)
        : mtc_pin(other.mtc_pin),					  // Makes sure mtc_pin flag is preserved
		  time_ms(other.time_ms),                     // Copy the time_ms
          _ticks(other._ticks),       				  // Copy the position ticks
          talkie_device(other.talkie_device),             // Copy the pointer to the TalkieDevice
          talkie_message(other.talkie_message),           // Copy the talkie_message vector
          priority(other.priority),                   // Copy the priority
          delay_time_ms(other.delay_time_ms),         // Copy the delay_time_ms
          note_off_pin(other.note_off_pin),           // Copy the note off pin too
          removed_note(other.removed_note)            // Tags the note pin as removed
    { }


	bool isAnMtcPin() const {
		return mtc_pin;
	}
	

	void setTime_ms(double time_milliseconds) {
		time_ms = time_milliseconds;
	}

    double getTime_ms() const {
        return time_ms;
    }


    void setPositionTicks(uint32_t ticks) {
        _ticks = ticks;
    }

    uint32_t getPositionTicks() const {
        return _ticks;
    }


    TalkieDevice *getTalkieDevice() const {
        return talkie_device;
    }


    void pluckTooth() {
		if (talkie_device != nullptr)
			talkie_device->sendMessage(&talkie_message);
	}


    void addDelayTime(double delay_time_ms) {
        this->delay_time_ms += delay_time_ms;
    }

    double getDelayTime() const {
        return this->delay_time_ms;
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


    unsigned char getPriority() const {
        return this->priority;
    }


    TalkieDevice * const getDevice() const {
        return this->talkie_device;
    }

	
	void setNoteOffPin(TalkiePin* note_off_pin) {
		if (this->note_off_pin == nullptr) {
			this->note_off_pin = note_off_pin;
		}
	}

	TalkiePin* getNoteOffPin() {
		return note_off_pin;
	}


	void removeNote() {
		removed_note = true;
		if (note_off_pin != nullptr) {
			note_off_pin->removed_note = true;
		}
	}

	bool noteRemoved() const {
		return removed_note;
	}


public:
	// For the sorting
    bool operator< (const TalkiePin& mp) const {
		if (_ticks != mp._ticks) { return _ticks < mp._ticks; }
		return priority < mp.priority;
	}


    // Intended for Automation messages only
    bool operator == (const TalkiePin &midi_pin) {
        // mapped by status byte, so, with the same action type for sure
        switch (this->getAction()) {
            case action_control_change:
            case action_key_pressure:
                return this->getDataByte(2) == midi_pin.getDataByte(2);		// Value or Pressure
            case action_pitch_bend:
                return this->getDataByte(1) == midi_pin.getDataByte(1) ||
                        this->getDataByte(2) == midi_pin.getDataByte(2);	// LSB and MSB
            case action_channel_pressure:
                return this->getDataByte(1) == midi_pin.getDataByte(1);		// Pressure
        }
        return false;
    }
};



#endif // TALKIE_PIN_HPP