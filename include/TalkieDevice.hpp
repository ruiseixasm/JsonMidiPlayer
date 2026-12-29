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


class TalkiePin;


class TalkieDevice {
    private:
        const std::string name;
        const unsigned int port;
        const bool verbose;
        bool opened_port = false;
        bool unavailable_device = false;
    
    public:
        TalkieDevice(std::string device_name, unsigned int device_port, bool verbose = false)
                    : name(device_name), port(device_port), verbose(verbose) { }
    
        // Move constructor
        TalkieDevice(TalkieDevice &&other) noexcept : 
                name(std::move(other.name)), port(other.port), verbose(other.verbose),
                opened_port(other.opened_port) { }
    
        // Delete the copy constructor and copy assignment operator
        TalkieDevice(const TalkieDevice &) = delete;
        TalkieDevice &operator=(const TalkieDevice &) = delete;
    

        void openPort() {
			// if (!opened_port && !unavailable_device) {
			// 	try {
			// 		// SEND FIRST TALK TO WAKE UP FOR UNICAST
			// 		midiOut.openPort(port);
			// 		opened_port = true;
			// 		if (verbose) std::cout << "\t" << name << std::endl;
			// 	} catch (RtMidiError &error) {
			// 		unavailable_device = true;
			// 		std::cerr << "\t[FAIL] Device '" << name << "' is unavailable" << std::endl;
			// 	}
			// }
		}


        void closePort() {
			// if (opened_port) {
			// 	midiOut.closePort();
			// 	opened_port = false;
			// 	if (verbose) std::cout << "\t" << name << std::endl;
			// }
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
			// if (opened_port) {
			// 	midiOut.sendMessage(midi_message);
			// }
		}

	private:

        // Keeps TalkiePin pointers by Channel_Pitch (uint16_t) (similar to byte_16)
        std::unordered_map<uint16_t, TalkiePin*>		channelpitch_last_pins_note_on;			// For Note On tracking
        // Keeps TalkiePin dummy copies, thus NOT pointers of TalkiePin
        std::unordered_map<unsigned char, TalkiePin*> statusbyte_last_pins;    		// For Pitch Bend and Aftertouch
        std::unordered_map<uint16_t, TalkiePin*>      statusdatabyte_last_pins;		// For Control Change and Key Pressure
    
	public:

		void setLastNoteOnPin(uint16_t channel_pitch, TalkiePin* pluck_pin) {
			channelpitch_last_pins_note_on[channel_pitch] = pluck_pin;
		}

		TalkiePin* getLastNoteOnPin(uint16_t channel_pitch) const {
			auto it = channelpitch_last_pins_note_on.find(channel_pitch);
			
			if (it != channelpitch_last_pins_note_on.end()) {
				return it->second; // Last Note On
			}
			return nullptr; // Not found
		}


		void setLastStatusbyteOnPin(unsigned char status_byte, TalkiePin* pluck_pin) {
			statusbyte_last_pins[status_byte] = pluck_pin;
		}

		TalkiePin* getLastStatusbytePin(unsigned char status_byte) const {
			auto it = statusbyte_last_pins.find(status_byte);
			
			if (it != statusbyte_last_pins.end()) {
				return it->second; // Last Note On
			}
			return nullptr; // Not found
		}


		void setLastStatusDatabyteOnPin(uint16_t status_data_byte, TalkiePin* pluck_pin) {
			statusdatabyte_last_pins[status_data_byte] = pluck_pin;
		}

		TalkiePin* getLastStatusDatabytePin(uint16_t status_data_byte) const {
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


#endif // TALKIE_DEVICE_HPP