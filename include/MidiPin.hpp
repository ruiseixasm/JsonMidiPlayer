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

#ifndef MIDI_PIN_HPP
#define MIDI_PIN_HPP

#include "MidiDevice.hpp"


// Taken from: https://users.cs.cf.ac.uk/Dave.Marshall/Multimedia/node158.html

const unsigned char action_note_off         = 0x80; // Note off
const unsigned char action_note_on          = 0x90; // Note on
const unsigned char action_key_pressure     = 0xA0; // Polyphonic Key Pressure
const unsigned char action_control_change   = 0xB0; // Control Change
const unsigned char action_program_change   = 0xC0; // Program Change
const unsigned char action_channel_pressure = 0xD0; // Channel Pressure
const unsigned char action_pitch_bend       = 0xE0; // Pitch Bend
const unsigned char action_system           = 0xF0; // Device related Messages, System

const unsigned char system_sysex_start      = 0xF0; // Sysex Start
const unsigned char system_time_mtc         = 0xF1; // MIDI Time Code Quarter Frame
const unsigned char system_song_pointer     = 0xF2; // Song Position Pointer
const unsigned char system_song_select      = 0xF3; // Song Select
const unsigned char system_tune_request     = 0xF6; // Tune Request
const unsigned char system_sysex_end        = 0xF7; // Sysex End
const unsigned char system_timing_clock     = 0xF8; // Timing Clock
const unsigned char system_clock_start      = 0xFA; // Start
const unsigned char system_clock_continue   = 0xFB; // Continue
const unsigned char system_clock_stop       = 0xFC; // Stop
const unsigned char system_active_sensing   = 0xFE; // Active Sensing
const unsigned char system_system_reset     = 0xFF; // System Reset

// Based on MMC as CC of Arturia KeyStep
const unsigned char mmc_cc_play				= 54;	// Play
const unsigned char mmc_cc_stop				= 51;	// Stop
const unsigned char mmc_cc_rec				= 50;	// Record
// The Arturia KeyStep 37 and KeyStep Pro
const unsigned char mmc_cc_rewind			= 52;	// Rewind
const unsigned char mmc_cc_fast_forward		= 53;	// Fast Forward


static constexpr uint32_t TICKS_PER_BEAT 	= 960;	// Internal PPQN
static constexpr uint32_t CLOCKS_PER_BEAT 	= 24;   // MIDI spec
static constexpr uint32_t TICKS_PER_CLOCK 	= TICKS_PER_BEAT / CLOCKS_PER_BEAT;	// = 40



inline uint32_t getTicksFromBeats(uint32_t num, uint32_t den) {
	// Equivalent to Beat((uint32_t)(beats * TICKS_PER_BEAT + 0.5));
	if (den > 0) {
		return (num * TICKS_PER_BEAT + den / 2) / den;
	}
	return 0;
}



class MidiPin {

private:
	bool mtc_pin = false;	// By default it isn't an MPC pin (without a tick)
    double time_ms = 0.0;   // Set afterwards based on the _position_beat
    uint32_t _ticks = 0;
    const unsigned char priority;
    MidiDevice * const midi_device = nullptr;
    std::vector<unsigned char> midi_message;  // Replaces midi_message[3]
    // Auxiliary variable for the final loops playing!!
    double delay_time_ms = 0.0;

	// Links to the respective Note Off and note status as removed or not
	MidiPin* note_off_pin = nullptr;
	bool removed_note = false;

public:
    // Pin DEFAULT constructor, no arguments,
    // needed for emplace and insert of the std::unordered_map inside MidiDevice class !!
    MidiPin()
        : time_ms(0.0),                 // Default to 0.0
        _ticks(0),                    	// Default to 0
        priority(0),                    // Default to 0
        midi_device(nullptr),           // Default to nullptr
        midi_message(),                 // Default to an empty vector
        delay_time_ms(0.0)             // Default to 0.0
    { }


    // Pin constructor from position_beats (num, den)
    MidiPin(uint32_t num, uint32_t den, MidiDevice* midi_device,
        const std::vector<unsigned char>& json_midi_message, const unsigned char priority = 0xFF)
            : _ticks(getTicksFromBeats(num, den)),
            midi_device(midi_device),
            midi_message(json_midi_message),    // Directly initialize midi_message
            priority(priority)
        { }


    // Pin constructor from ticks
    MidiPin(uint32_t ticks, MidiDevice* midi_device,
        const std::vector<unsigned char>& json_midi_message, const unsigned char priority = 0xFF)
            : _ticks(ticks),
            midi_device(midi_device),
            midi_message(json_midi_message),    // Directly initialize midi_message
            priority(priority)
        { }


    // Pin constructor from time_ms without ticks set
    MidiPin(double time_ms, MidiDevice* midi_device,
        const std::vector<unsigned char>& json_midi_message, const unsigned char priority = 0xFF)
            : mtc_pin(true),	// If set by `time_ms`, then it is an MPC pin
			time_ms(time_ms),
            midi_device(midi_device),
            midi_message(json_midi_message),    // Directly initialize midi_message
            priority(priority)
        { }


    // Pin copy constructor
    MidiPin(const MidiPin& other)
        : mtc_pin(other.mtc_pin),					  // Makes sure mtc_pin flag is preserved
		  time_ms(other.time_ms),                     // Copy the time_ms
          _ticks(other._ticks),       				  // Copy the position ticks
          midi_device(other.midi_device),             // Copy the pointer to the MidiDevice
          midi_message(other.midi_message),           // Copy the midi_message vector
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


    MidiDevice *getMidiDevice() const {
        return midi_device;
    }


    void pluckTooth() {
		if (midi_device != nullptr)
			midi_device->sendMessage(&midi_message);
	}


    void addDelayTime(double delay_time_ms) {
        this->delay_time_ms += delay_time_ms;
    }

    double getDelayTime() const {
        return this->delay_time_ms;
    }


    std::vector<unsigned char> getMessage() const {
        return this->midi_message; // Returns a copy
    }


    void setStatusByte(unsigned char status_byte) {
        this->midi_message[0] = status_byte;
    }

    unsigned char getStatusByte() const {
        return this->midi_message[0];
    }


    void setDataByte(int nth_byte, unsigned char data_byte) {
        this->midi_message[nth_byte] = data_byte;
    }

    unsigned char getDataByte(int nth_byte = 1) const {
        return this->midi_message[nth_byte];
    }


    unsigned char getChannel() const {
        return this->midi_message[0] & 0x0F;
    }


    unsigned char getAction() const {
        return this->midi_message[0] & 0xF0;
    }


    unsigned char getPriority() const {
        return this->priority;
    }


    MidiDevice * const getDevice() const {
        return this->midi_device;
    }

	
	void setNoteOffPin(MidiPin* note_off_pin) {
		if (this->note_off_pin == nullptr) {
			this->note_off_pin = note_off_pin;
		}
	}

	MidiPin* getNoteOffPin() {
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
    bool operator< (const MidiPin& mp) const {
		if (_ticks != mp._ticks) { return _ticks < mp._ticks; }
		return priority < mp.priority;
	}


    // Intended for Automation messages only
    bool operator == (const MidiPin &midi_pin) {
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



#endif // MIDI_PIN_HPP