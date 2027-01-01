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

#ifndef MIDI_DEVICE_HPP
#define MIDI_DEVICE_HPP

#include "RtMidi.h"             // Includes the necessary MIDI library
#include <cstdint>
#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <chrono>               // Include for std::chrono::seconds


class MidiPin;


class MidiDevice {
    private:
        RtMidiOut midiOut;
        const std::string name;
        const unsigned int port;
        const bool verbose;
        bool opened_port = false;
        bool unavailable_device = false;

		size_t *ports_opening = nullptr;
    
    public:
        MidiDevice(std::string device_name, unsigned int device_port, bool verbose = false, size_t *ports_opening = nullptr)
                    : name(device_name), port(device_port), verbose(verbose), ports_opening(ports_opening) { }
    
        // Move constructor
        MidiDevice(MidiDevice &&other) noexcept : midiOut(std::move(other.midiOut)),
                name(std::move(other.name)), port(other.port), verbose(other.verbose),
                opened_port(other.opened_port), ports_opening(other.ports_opening) { }
    
        // Delete the copy constructor and copy assignment operator
        MidiDevice(const MidiDevice &) = delete;
        MidiDevice &operator=(const MidiDevice &) = delete;
    

        bool openPort() {

			if (!opened_port && !unavailable_device) {

				//
				// Where the Device Port is connected/opened (Main reason for errors)
				//
				auto port_opening_start = std::chrono::steady_clock::now();

				try {
					midiOut.openPort(port);
					opened_port = true;
					if (verbose) std::cout << "\t" << name << std::endl;
				} catch (RtMidiError &error) {
					unavailable_device = true;
					std::cerr << "\t[FAIL] Device '" << name << "' is unavailable" << std::endl;
				}

				auto port_opening_finish = std::chrono::steady_clock::now();
				auto port_processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(port_opening_finish - port_opening_start);
				*ports_opening += port_processing_time.count();
			}
			return opened_port;
		}


        void closePort() {
			if (opened_port) {
				midiOut.closePort();
				opened_port = false;
				if (verbose) std::cout << "\t" << name << std::endl;
			}
		}


		bool isConnected() const {
			return opened_port;
		}


		bool isAvailable() const {
			return !unavailable_device;
		}


        const std::string& getName() const {
			return name;
		}


        void sendMessage(const std::vector<unsigned char> *midi_message) {
			if (opened_port) {
				midiOut.sendMessage(midi_message);
			}
		}

	private:

        // Keeps MidiPin pointers by Channel_Pitch (uint16_t) (similar to byte_16)
        std::unordered_map<uint16_t, MidiPin*>		channelpitch_last_pins_note_on;			// For Note On tracking
        // Keeps MidiPin dummy copies, thus NOT pointers of MidiPin
        std::unordered_map<unsigned char, MidiPin*> statusbyte_last_pins;    		// For Pitch Bend and Aftertouch
        std::unordered_map<uint16_t, MidiPin*>      statusdatabyte_last_pins;		// For Control Change and Key Pressure
    
	public:

		void setLastNoteOnPin(uint16_t channel_pitch, MidiPin* pluck_pin) {
			channelpitch_last_pins_note_on[channel_pitch] = pluck_pin;
		}

		MidiPin* getLastNoteOnPin(uint16_t channel_pitch) const {
			auto it = channelpitch_last_pins_note_on.find(channel_pitch);
			
			if (it != channelpitch_last_pins_note_on.end()) {
				return it->second; // Last Note On
			}
			return nullptr; // Not found
		}


		void setLastStatusbyteOnPin(unsigned char status_byte, MidiPin* pluck_pin) {
			statusbyte_last_pins[status_byte] = pluck_pin;
		}

		MidiPin* getLastStatusbytePin(unsigned char status_byte) const {
			auto it = statusbyte_last_pins.find(status_byte);
			
			if (it != statusbyte_last_pins.end()) {
				return it->second; // Last Note On
			}
			return nullptr; // Not found
		}


		void setLastStatusDatabyteOnPin(uint16_t status_data_byte, MidiPin* pluck_pin) {
			statusdatabyte_last_pins[status_data_byte] = pluck_pin;
		}

		MidiPin* getLastStatusDatabytePin(uint16_t status_data_byte) const {
			auto it = statusdatabyte_last_pins.find(status_data_byte);
			
			if (it != statusdatabyte_last_pins.end()) {
				return it->second; // Last Note On
			}
			return nullptr; // Not found
		}


		void clearLastPins() {
			channelpitch_last_pins_note_on.clear();
			statusbyte_last_pins.clear();
			statusdatabyte_last_pins.clear();
		}
    };


#endif // MIDI_DEVICE_HPP