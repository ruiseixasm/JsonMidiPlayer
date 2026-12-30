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

#ifndef MIDI_JSON_PLAYER_CONSTANTS_HPP
#define MIDI_JSON_PLAYER_CONSTANTS_HPP

#include <cstdint>


#define FILE_TYPE "Json Midi Player"
#define FILE_URL  "https://github.com/ruiseixasm/JsonMidiPlayer"
#define VERSION   "8.6.0"
#define DRAG_DURATION_MS (1000.0/((120/60)*24))

// #define DEBUGGING true	// UNCOMMENT THIS LINE FOR DEBUGGING METRICS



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



#endif // MIDI_JSON_PLAYER_CONSTANTS_HPP