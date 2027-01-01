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
#ifndef MIDI_JSON_PLAYER_HPP
#define MIDI_JSON_PLAYER_HPP

#include "MidiDevice.hpp"
#include "MidiPin.hpp"
#include "TalkieMessage.hpp"
#include "TalkieDevices.hpp"
#include "TalkiePin.hpp"
#include "TempoClocking.hpp"


#include <iostream>
#include <string>
#include <array>
#include <vector>
#include <list>
#include <unordered_set>
#include <algorithm>
#include <cmath>                // For std::round
#include <cstdlib>
#include <thread>               // Include for std::this_thread::sleep_for
#include <chrono>               // Include for std::chrono::seconds
#include <nlohmann/json.hpp>    // Include the JSON library
#include <memory>
#include <iomanip>              // For std::fixed and std::setprecision

#ifdef _WIN32
    #define NOMINMAX    // disables the definition of min and max macros.
    #include <Windows.h>
    #include <processthreadsapi.h> // For SetProcessInformation
#else
    #include <pthread.h>
    #include <time.h>
#endif



// Declare the function in the header file
void disableBackgroundThrottling();
void setRealTimeScheduling();
void highResolutionSleep(long long microseconds);

int play(const char* json_str, int loops = 1, int bpm = 0, int rec_transport = 0, std::string from = "", int mtc_fps = 30, bool verbose = false);



struct PlayReporting {
	size_t json_processing  = 0;    // milliseconds
	size_t ports_opening  	= 0;    // milliseconds
	size_t total_generated  = 0;
	size_t total_validated  = 0;
	size_t total_incorrect  = 0;
	size_t total_redundant  = 0;
	size_t total_unconnected  = 0;
	double total_drag       = 0.0;
	double total_delay      = 0.0;
	double maximum_delay    = 0.0;
	double minimum_delay    = 0.0;
	double average_delay    = 0.0;
	double sd_delay         = 0.0;
};



class Player {

	// If both are members of the same class,
	// declare talkie_sender before existing_talkie_devices.
	// C++ destroys members in reverse declaration order.
	TalkieSender talkie_sender;

	std::chrono::steady_clock::time_point data_processing_start;
	PlayReporting play_reporting;

	Clocking clocking;

    std::vector<MidiDevice> existing_midi_devices;
    std::vector<TalkieDevices> existing_talkie_devices;

    std::list<MidiPin> prerollMidiPins;
    std::list<MidiPin> clockedMidiPins;
    std::list<TalkiePin> prerollTalkiePins;
    std::list<TalkiePin> clockedTalkiePins;

	std::list<PlayerPin*> prerollPlayerPins;
	std::list<PlayerPin*> clockedPlayerPins;

    std::list<MidiPin> mtcMidiPins;


    #ifdef DEBUGGING
    std::chrono::steady_clock::time_point debugging_start;
    std::chrono::steady_clock::time_point debugging_now;
    std::chrono::steady_clock::time_point debugging_last;
    #endif

public:

	Player() {
		
		disableBackgroundThrottling();
		// Set real-time scheduling
		setRealTimeScheduling();
    
		#ifdef DEBUGGING
		debugging_start = std::chrono::steady_clock::now();
		debugging_now = debugging_start;
		debugging_last = debugging_start;
		#endif

	}


    ~Player() {
        talkie_sender.stop();
    }


	int readMidiDevices(bool verbose) {

        try {
            RtMidiOut midiOut;  // Temporary MidiOut manipulator
            unsigned int nPorts = midiOut.getPortCount();
            if (nPorts == 0) {
                std::cerr << "[ERROR] No output Midi ports exist\n";
                return 7;
            }
            if (verbose) std::cout << "Existing output Midi devices:\n";
            for (unsigned int i = 0; i < nPorts; i++) {
                std::string portName = midiOut.getPortName(i);
                if (verbose) std::cout << "\t" << portName << std::endl;
                existing_midi_devices.push_back(MidiDevice(portName, i, verbose, &(play_reporting.ports_opening)));   // The object is copied
            }
            if (existing_midi_devices.empty()) {
                std::cerr << "\t[ERROR] No output Midi devices exist\n";
                return 8;
            }
        } catch (RtMidiError &error) {
            error.printMessage();
            return EXIT_FAILURE;
        }
		
        #ifdef DEBUGGING
        debugging_now = std::chrono::steady_clock::now();
        auto completion_time = std::chrono::duration_cast<std::chrono::microseconds>(debugging_now - debugging_last);
        long long completion_time_us = completion_time.count();
        std::cout << "\t\tMIDI DEVICES FULLY PROCESSED IN: " << completion_time_us << " microseconds" << std::endl;
        debugging_last = std::chrono::steady_clock::now();
        #endif

		return 0;
	}


private:

	static int validateFile(const nlohmann::json& root) {

        try {
			// index the first element, the only one
			const auto& jsonData = root.at(0);

			nlohmann::json jsonFileType;
			nlohmann::json jsonFileUrl;

			try
			{
				jsonFileType = jsonData["filetype"];
				jsonFileUrl = jsonData["url"];
			}
			catch (nlohmann::json::parse_error& ex)
			{
				std::cerr << "[ERROR] Unable to extract json filetype and url: " << ex.byte << std::endl;
				return 10;
			}
			
			if (jsonFileType != FILE_TYPE || jsonFileUrl != FILE_URL) {
				std::cerr << "[ERROR] Wrong type of file" << std::endl;
				return 11;
			}
		} catch (const nlohmann::json::exception& e) {
            std::cerr << "[ERROR] JSON filetype and url loading error: " << e.what() << std::endl;
			return 32;
        }
		return 0;
	}


	int loadClocking(const nlohmann::json& root, int bpm, std::unordered_map<std::string, MidiDevice*>& midi_devices_by_name) {

        try {
			nlohmann::json jsonFileClocking;

			// index the first element, the only one
			const auto& jsonData = root.at(0);
			jsonFileClocking = jsonData["clocking"];

			// Set Length
			const auto& lb = jsonFileClocking.at("length_beats");
			uint32_t length_beats_num = lb.at(0).get<uint32_t>();
			uint32_t length_beats_den = lb.at(1).get<uint32_t>();
			clocking.setClockedLengthTicks(length_beats_num, length_beats_den);

			if (bpm > 0) {
				int16_t bpm_10 = (int16_t)bpm * 10;
				clocking.addTempo(bpm_10, 0, 1);

			} else {
				// Load the Tempos
				nlohmann::json jsonFileClocking_tempos = jsonFileClocking.at("tempos");
				if (jsonFileClocking_tempos.is_array() && !jsonFileClocking_tempos.empty()) {
					try {
						for (auto jsonClockingTempo : jsonFileClocking_tempos) {

							int16_t bpm_10 = jsonClockingTempo["bpm_10"];
							const auto& pb = jsonClockingTempo.at("position_beats");
							uint32_t position_beats_num = pb.at(0).get<uint32_t>();
							uint32_t position_beats_den = pb.at(1).get<uint32_t>();
							clocking.addTempo(
								bpm_10, position_beats_num, position_beats_den
							);
						}
					} catch (const nlohmann::json::exception& e) {
						std::cerr << "[ERROR] Loading Tempos, JSON error: " << e.what() << std::endl;
						return 12;
					} catch (const std::exception& e) {
						std::cerr << "[ERROR] Loading Tempos, Error: " << e.what() << std::endl;
						return 13;
					} catch (...) {
						std::cerr << "[ERROR] Loading Tempos, Unknown error occurred" << std::endl;
						return 14;
					}
				}
			}

			// [&] means: "This lambda may use variables from the surrounding function, and capture them by reference."
			auto load_clocking_devices = [&](const char* json_key, auto add_device) -> int {

				nlohmann::json json_devices = jsonFileClocking.at(json_key);

				if (json_devices.is_array() && !json_devices.empty()) {

					try {

						for (std::string json_device_name : json_devices) {

							for (auto& single_midi_device : existing_midi_devices) {

								if (single_midi_device.getName().find(json_device_name) != std::string::npos) {

									midi_devices_by_name[json_device_name] = &single_midi_device;

									//
									// Where the Device Port is connected/opened (Main reason for errors)
									//
									auto port_opening_start = std::chrono::steady_clock::now();
									single_midi_device.openPort();
									auto port_opening_finish = std::chrono::steady_clock::now();
									auto port_processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(
										port_opening_finish - port_opening_start
									);
									play_reporting.ports_opening += port_processing_time.count();

									add_device(&single_midi_device);
									break;	// Clocking connects ALL named devices BUT matches ONLY one per name
								}
							}
						}

					} catch (const nlohmann::json::exception& e) {
						std::cerr << "[ERROR] Loading: '" << json_key << "', JSON error: " << e.what() << std::endl;
						return 1;
					} catch (const std::exception& e) {
						std::cerr << "[ERROR] Loading: '" << json_key << "', Error: " << e.what() << std::endl;
						return 2;
					} catch (...) {
						std::cerr << "[ERROR] Loading: '" << json_key << "', Unknown error occurred" << std::endl;
						return 3;
					}
				}
				return 0;
			};

			int clocked_error = load_clocking_devices(
					"clocked_devices",
					[&](MidiDevice* device) { clocking.addClockedDevice(device); }
				);
			if (clocked_error) {
				return 14 + 3*0 + clocked_error;	// First one is the 15
			}

			int transport_error = load_clocking_devices(
					"transport_devices",
					[&](MidiDevice* device) { clocking.addTransportDevice(device); }
				);
			if (transport_error) {
				return 14 + 3*1 + transport_error;
			}

			int mmc_error = load_clocking_devices(
					"mmc_devices",
					[&](MidiDevice* device) { clocking.addMMCDevice(device); }
				);
			if (mmc_error) {
				return 14 + 3*2 + mmc_error;
			}

			int mtc_error = load_clocking_devices(
					"mtc_devices",
					[&](MidiDevice* device) { clocking.addMTCDevice(device); }
				);
			if (mtc_error) {
				return 14 + 3*3 + mtc_error;	// Last one is 14 + 9 + 3 == 14 + 12 == 26
			}
		} catch (const nlohmann::json::exception& e) {
            std::cerr << "[ERROR] JSON Clock loading error: " << e.what() << std::endl;
			return 32;
		}
		return 0;
	}


	int loadTalkie(const nlohmann::json& root, std::string from) {

		if (from == "") {
			try {
				nlohmann::json jsonFileTalkie;

				// index the first element, the only one
				const auto& jsonData = root.at(0);
				jsonFileTalkie = jsonData.at("talkie");

				talkie_sender.setFrom(jsonFileTalkie.at("from"));

			} catch (const nlohmann::json::parse_error& e) {
				std::cerr << "[ERROR] JSON Talkie parse error: " << e.what() << std::endl;
				return 37;
			} catch (const nlohmann::json::exception& e) {
				std::cerr << "[FAIL] JSON Talkie field NOT present: " << e.what() << std::endl;
			}
		} else {
			talkie_sender.setFrom(from);
		}
		#ifdef DEBUGGING
        std::cout << "\n\t\tSET FROM NAME" << std::endl;
		#endif
		return 0;
	}


	static void removeDuplicates(std::vector<std::string>& device_names) {

		std::unordered_set<std::string> seen;

		device_names.erase(
			std::remove_if(device_names.begin(), device_names.end(),
				[&seen](const std::string& name) {
					return !seen.insert(name).second;
				}),
			device_names.end()
		);
	}


	MidiDevice* findMidiDevice(const std::vector<std::string> &unique_name_devices) {
		
		for (const auto device_name : unique_name_devices) {
			for (MidiDevice& device : existing_midi_devices) {
				if (device.getName() == device_name) return &device;
			}
		}
		return nullptr;
	}


	MidiDevice* getMidiDevice(const std::vector<std::string> &unique_name_devices, std::unordered_map<std::string, MidiDevice*>& midi_devices_by_name) {
		
		// It's a list of Devices that is given as Device
		for (std::string device_name : unique_name_devices) {
			
			// Search for already existing Midi device
			if (midi_devices_by_name.find(device_name) != midi_devices_by_name.end()) {
				return midi_devices_by_name[device_name];	// Device already picked up (repeated ones are skip)
			}
	
			// 
			for (auto &single_midi_device : existing_midi_devices) {
				if (single_midi_device.getName().find(device_name) != std::string::npos) {

					midi_devices_by_name[device_name] = &single_midi_device; 
					return &single_midi_device;
				}
			}
		}
		return nullptr;
	}

	
	TalkieDevices* getTalkieDevices(const std::vector<std::string> &unique_name_devices, bool verbose) {
		
        existing_talkie_devices.push_back(TalkieDevices(unique_name_devices, verbose));   // The object is copied
		return &(existing_talkie_devices.back());
	}


	TalkieDevices* findTalkieDevices(const std::vector<std::string> &unique_name_devices) {
		
		for (TalkieDevices& devices : existing_talkie_devices) {
			if (devices.getDevices() == unique_name_devices) return &devices;
		}
		return nullptr;
	}


	static unsigned char setMidiMessage(std::vector<unsigned char>& midi_message, unsigned char message_action, const nlohmann::json& json_midi_message) {

		// Just the declarations, no need to set them
		unsigned char data_byte_1;
		unsigned char data_byte_2;

		// Where the Midi message_type is set
		switch (message_action) {
			case action_note_off:
			case action_note_on:
			case action_control_change:
			case action_pitch_bend:
			case action_key_pressure:
			{
				// This is already a try catch situation
				data_byte_1 = json_midi_message["data_byte_1"];
				data_byte_2 = json_midi_message["data_byte_2"];
				if (data_byte_1 & 128 | data_byte_2 & 128)
					return {};
				midi_message.push_back(data_byte_1);
				midi_message.push_back(data_byte_2);
			}
			break;
			case action_program_change:
			case action_channel_pressure:
			{
				data_byte_1 = json_midi_message["data_byte"];
				if (data_byte_1 & 128)
					return {};
				midi_message.push_back(data_byte_1);
			}
			break;
			default: break;
		}
		return messagePriority(message_action, data_byte_1);				
	}


	
	int loadPlaylist(const nlohmann::json& root, std::unordered_map<std::string, MidiDevice*>& midi_devices_by_name, bool verbose) {

        try {
			const auto& jsonData = root.at(0);
			nlohmann::json jsonFilePlaylist;
			jsonFilePlaylist = jsonData["playlist"];

			// Check if jsonFilePlaylist is a non-empty array
			if (jsonFilePlaylist.is_array() && !jsonFilePlaylist.empty()) {

				// Keeps the last called device in the JsonMidiPlayer file
				MidiDevice* last_called_midi_device = nullptr;
				TalkieDevices* last_called_talkie_devices = nullptr;

				// Keeps track of pre-roll or clocked list being used
				std::list<MidiPin> *midi_pins_list_selected = nullptr;
				std::list<TalkiePin> *talkie_pins_list_selected = nullptr;

				// Keeps track of the last Note On or Toggle On pin
				MidiPin* note_on_pin = nullptr;
				TalkiePin* toggle_on_pin = nullptr;

				for (auto jsonPlaylistItem : jsonFilePlaylist)
				{
					// Most of the time it's a midi_message being processed, so it makes sense to be the first to check
					if (jsonPlaylistItem.contains("midi_message")) {

						play_reporting.total_incorrect++;

						// Create an API with the default API
						try
						{
							unsigned char status_byte = jsonPlaylistItem["midi_message"]["status_byte"];
							std::vector<unsigned char> midi_message = { status_byte }; // Starts the midi_message to a new Status Byte
							unsigned char message_action = status_byte & 0xF0;

							const auto& pb = jsonPlaylistItem.at("position_beats");
							int32_t position_beats_num = pb.at(0).get<int32_t>();
							int32_t position_beats_den = pb.at(1).get<int32_t>();
							
							if (position_beats_den <= 0) {
								continue;
							}

							auto* midiPins = &clockedMidiPins;

							// Checks if it's a Pre-roll
							if (message_action == action_note_off && midi_pins_list_selected != nullptr) {
								// Note Off always comes next to Note On in the playlist (in sequence)
								midiPins = midi_pins_list_selected;
								if (midiPins == &prerollMidiPins) {
									if (position_beats_num > 0) {
										position_beats_num = 0;
									} else {
										position_beats_num = -position_beats_num;
									}
								}

							} else if (position_beats_num < 0) {
								if (position_beats_num == INT32_MIN) {
									continue;
								}
								midiPins = &prerollMidiPins;
								position_beats_num = -position_beats_num;
							}
							midi_pins_list_selected = midiPins;

							unsigned char priority = setMidiMessage(midi_message, message_action, jsonPlaylistItem["midi_message"]);
							
							// After the note on it always comes the respective note Off
							if (message_action == action_note_off) {
								note_on_pin = &(midiPins->back());
							}

							// `emplace_back` is faster than `push_back` because avoids an extra copy
							midiPins->emplace_back(
								static_cast<uint32_t>(position_beats_num), static_cast<uint32_t>(position_beats_den),
								last_called_midi_device, midi_message, priority
							);

							// After the note on it always comes the respective note Off
							if (message_action == action_note_off) {
								note_on_pin->setNoteOffPin( &(midiPins->back()) );
							}

							play_reporting.total_incorrect--;    // Cancels out the initial ++ increase at the beginning of the for loop
							play_reporting.total_validated++;
						}
						catch (const nlohmann::json::exception& e) {
							std::cerr << "[ERROR] Loading Midi Message JSON error: " << e.what() << std::endl;
							return 27;
						} catch (const std::exception& e) {
							std::cerr << "[ERROR] Loading Midi Message Error: " << e.what() << std::endl;
							return 28;
						} catch (...) {
							std::cerr << "[ERROR] Loading Midi Message Unknown error occurred" << std::endl;
							return 29;
						}

					} else if (jsonPlaylistItem.contains("talkie_message")) {

						play_reporting.total_incorrect++;

						// Create an API with the default API
						try
						{
							std::string message = jsonPlaylistItem["talkie_message"]["message"];

							const auto& pb = jsonPlaylistItem.at("position_beats");
							int32_t position_beats_num = pb.at(0).get<int32_t>();
							int32_t position_beats_den = pb.at(1).get<int32_t>();
							
							if (position_beats_den <= 0) {
								continue;
							}

							auto* talkiePins = &clockedTalkiePins;

							if (message == "off" && talkie_pins_list_selected != nullptr) {
								talkiePins = talkie_pins_list_selected;
								if (talkiePins == &prerollTalkiePins) {
									if (position_beats_num > 0) {
										position_beats_num = 0;
									} else {
										position_beats_num = -position_beats_num;
									}
								}
							} else if (position_beats_num < 0) {
								if (position_beats_num == INT32_MIN) {
									continue;
								}
								talkiePins = &prerollTalkiePins;
								position_beats_num = -position_beats_num;
							}

							#ifdef DEBUGGING
							std::cout << "\t\tTalkie message type: " << message << std::endl;
							#endif

							// After the note on it always comes the respective note Off
							if (message == "off") {
								toggle_on_pin = &(talkiePins->back());
								TalkieMessage talkie_message{ toggle_on_pin->getMessage() };
								talkie_message.setMessageType(MessageType::TALKIE_MT_OFF);

								// `emplace_back` is faster than `push_back` because avoids an extra copy
								talkiePins->emplace_back(
									static_cast<uint32_t>(position_beats_num), static_cast<uint32_t>(position_beats_den),
									last_called_talkie_devices, talkie_message, 0xFE
								);
								
								// After the note on it always comes the respective note Off
								toggle_on_pin->setToggleOffPin( &(talkiePins->back()) );

							} else {
								MessageType message_type = MessageType::TALKIE_MT_ON;
								if (message == "set") {
									message_type = MessageType::TALKIE_MT_SET;
								}

								const auto& action = jsonPlaylistItem["talkie_message"]["action"];
								if (action.is_number_integer()) {
									TalkieMessage talkie_message{
										action.get<int>(),
										message_type,
										jsonPlaylistItem["talkie_message"]["channel_0"],
										jsonPlaylistItem["talkie_message"]["value"]
									};

									// `emplace_back` is faster than `push_back` because avoids an extra copy
									talkiePins->emplace_back(
										static_cast<uint32_t>(position_beats_num), static_cast<uint32_t>(position_beats_den),
										last_called_talkie_devices, talkie_message, 0xFF
									);
								}
								else if (action.is_string()) {
									TalkieMessage talkie_message{
										action.get<std::string>(),
										message_type,
										jsonPlaylistItem["talkie_message"]["channel_0"],
										jsonPlaylistItem["talkie_message"]["value"]
									};

									// `emplace_back` is faster than `push_back` because avoids an extra copy
									talkiePins->emplace_back(
										static_cast<uint32_t>(position_beats_num), static_cast<uint32_t>(position_beats_den),
										last_called_talkie_devices, talkie_message, 0xFF
									);
								}
							}

							play_reporting.total_incorrect--;    // Cancels out the initial ++ increase at the beginning of the for loop
							play_reporting.total_validated++;
						}
						catch (const nlohmann::json::exception& e) {
							std::cerr << "[ERROR] Loading Talkie Message JSON error: " << e.what() << std::endl;
							return 34;
						} catch (const std::exception& e) {
							std::cerr << "[ERROR] Loading Talkie Message Error: " << e.what() << std::endl;
							return 35;
						} catch (...) {
							std::cerr << "[ERROR] Loading Talkie Message Unknown error occurred" << std::endl;
							return 36;
						}

					// Where the last device is updated based on the json "device" input (repeated ones are skip)
					} else if (jsonPlaylistItem.contains("devices")) {

						// The devices JSON list key
						nlohmann::json json_device_names = jsonPlaylistItem["devices"];
        				std::vector<std::string> unique_name_devices = json_device_names.get<std::vector<std::string>>();
						removeDuplicates(unique_name_devices);

						last_called_talkie_devices = findTalkieDevices(unique_name_devices);

						if (last_called_talkie_devices == nullptr) {
							
							last_called_midi_device = getMidiDevice(unique_name_devices, midi_devices_by_name);
							last_called_talkie_devices = getTalkieDevices(unique_name_devices, verbose);
						} else {
							
							last_called_midi_device = findMidiDevice(unique_name_devices);
						}
					}
				}

			} else {
				std::cerr << "[ERROR] JSON Playlist file is empty" << std::endl;
				return 30;
			}
		} catch (const nlohmann::json::exception& e) {
            std::cerr << "[ERROR] JSON Playlist loading error: " << e.what() << std::endl;
			return 32;
		}
		return 0;
	}


public:

	int loadJsonContent(const char* json_str, int bpm, std::string from, bool verbose) {

        if (verbose) std::cout << "Midi devices connected:" << std::endl;

        data_processing_start = std::chrono::steady_clock::now();

        try {

			nlohmann::json root = nlohmann::json::parse(json_str);

			int validation_error = validateFile(root);
			if (validation_error) return validation_error;

			// Dictionary where the key is a JSON list (Due to Clocking midi messages)
			std::unordered_map<std::string, MidiDevice*> midi_devices_by_name;
			
			int clocking_error = loadClocking(root, bpm, midi_devices_by_name);
			if (clocking_error) return clocking_error;

			int talkie_error = loadTalkie(root, from);
			if (talkie_error) return talkie_error;

			int playlist_error = loadPlaylist(root, midi_devices_by_name, verbose);
			if (playlist_error) return playlist_error;

        } catch (const nlohmann::json::exception& e) {
            std::cerr << "[ERROR] JSON loading error: " << e.what() << std::endl;
			return 32;
        }
		
        #ifdef DEBUGGING
        debugging_now = std::chrono::steady_clock::now();
        auto completion_time = std::chrono::duration_cast<std::chrono::microseconds>(debugging_now - debugging_last);
        long long completion_time_us = completion_time.count();
        std::cout << "\t\tJSON DATA FULLY PROCESSED IN: " << completion_time_us << " microseconds" << std::endl;
        debugging_last = std::chrono::steady_clock::now();
        #endif

		return 0;
	}

private:

	void sanitizeMidiPins(std::list<MidiPin>& midiPins) {

		clockedMidiPins.sort();	// Makes sure pins are sorted first

		// remove redundant pins
		for (auto pin_it = midiPins.begin(); pin_it != midiPins.end(); ) {

			// Auxiliary variables
			MidiPin &pluck_pin = *pin_it;	// Just an handy conversion
			MidiDevice* pluck_device = pluck_pin.getDevice();

			// Starts by removing any pin WITHOUT a Pluck Device (Safe Code)
			if (pluck_device == nullptr) {
				pin_it = midiPins.erase(pin_it);
				++(play_reporting.total_redundant);
				++(play_reporting.total_unconnected);
				continue;	// Applies to the `for` loop (`switch` has no `continue`)
			}

			// Position beats and ticks
			const uint32_t pin_actual_position_ticks = pluck_pin.getPositionTicks();
			const auto midi_action = pluck_pin.getAction();

			switch (midi_action) {
				case action_note_off:
				{
					if (pluck_pin.noteRemoved()) {
						pin_it = midiPins.erase(pin_it);
						++(play_reporting.total_redundant);  // Note Off as no Note On pair (STATS)
						// By erasing a pin above, there is no need to increase the pin iterator
						continue;
					}
					++pin_it; // Only increments if no removal
				}
				break;
				case action_note_on:
				{
					MidiPin* pluck_note_off_pin = pluck_pin.getNoteOffPin();
					if (pluck_note_off_pin == nullptr) {	// Unclosed notes shouldn't be played at all
						
						pin_it = midiPins.erase(pin_it);	// Can't trigger the same note twice at the same time
						++(play_reporting.total_redundant);	// STATS
						// By erasing a pin above, there is no need to increase the pin iterator
						continue;
					} else {

						uint16_t channel_pitch = pluck_pin.getChannel() << 8 | pluck_pin.getDataByte();
						auto last_note_on_pin = pluck_device->getLastNoteOnPin(channel_pitch);

						if (last_note_on_pin != nullptr) { // Note On in the dict found, if found then pressed times > 0!

							// Position beats and ticks
							const uint32_t last_note_position_ticks = last_note_on_pin->getPositionTicks();

							if (pin_actual_position_ticks == last_note_position_ticks) {
								// Transports the new overlapping finish to the previously pressed Note
								MidiPin* last_note_pin_note_off = last_note_on_pin->getNoteOffPin();
								if (last_note_pin_note_off != nullptr) {
									last_note_pin_note_off->setPositionTicks(
										pluck_note_off_pin->getPositionTicks()
									);
								}
								// Removes the overlapping note completely
								pluck_pin.removeNote();	// Sets as removed the respective Note Off too
								pin_it = midiPins.erase(pin_it);	// Can't trigger the same note twice at the same time
								++(play_reporting.total_redundant);	// STATS
								// By erasing a pin above, there is no need to increase the pin iterator
								continue;

							} else {	
								// Overlapping note, previous Note On Note Off need to be updated (No need for removal)
								MidiPin* last_note_note_off_pin = last_note_on_pin->getNoteOffPin();
								if (last_note_note_off_pin != nullptr) {	// Safe code
									// Only if overlapping is the Note Off position updated
									if (last_note_note_off_pin->getPositionTicks() > pin_actual_position_ticks) {
										// It's still triggerable, but bring forward the previous note note off
										last_note_note_off_pin->setPositionTicks(pin_actual_position_ticks);
									}
								}
							}
						}
						// First timer Note On
						// It's safe to use a direct reference given that the Note On midi_pin note parameters are never changed
						pluck_device->setLastNoteOnPin(channel_pitch, &pluck_pin);
						++pin_it; // Only increments if no removal
					}
				}
				break;
				case action_key_pressure:
				{
					uint16_t status_byte = pluck_pin.getStatusByte();
					uint16_t data_byte = pluck_pin.getDataByte(1);
					uint16_t status_data_byte =  status_byte << 8 | data_byte;
					auto last_status_data_byte_pin = pluck_device->getLastStatusDatabytePin(status_data_byte);

					if (last_status_data_byte_pin != nullptr) {  // Key found

						if (*last_status_data_byte_pin == pluck_pin) {
							pin_it = midiPins.erase(pin_it);
							++(play_reporting.total_redundant);
						} else {
							pluck_device->setLastStatusDatabyteOnPin(status_data_byte, &pluck_pin);
							++pin_it; // Only increment if no removal
						}
					} else {
						pluck_device->setLastStatusDatabyteOnPin(status_data_byte, &pluck_pin);
						++pin_it; // Only increment if no removal
					}
				}
				break;
				case action_pitch_bend:
				{
					unsigned char status_byte = pluck_pin.getStatusByte();
					auto last_status_byte_pin = pluck_device->getLastStatusbytePin(status_byte);

					if (last_status_byte_pin != nullptr) {  // Key found

						if (*last_status_byte_pin == pluck_pin) {
							pin_it = midiPins.erase(pin_it);
							++(play_reporting.total_redundant);
						} else {
							pluck_device->setLastStatusbyteOnPin(status_byte, &pluck_pin);
							++pin_it; // Only increment if no removal
						}
					} else {
						pluck_device->setLastStatusbyteOnPin(status_byte, &pluck_pin);
						++pin_it; // Only increment if no removal
					}
				}
				break;
				case action_channel_pressure:
				{
					unsigned char status_byte = pluck_pin.getStatusByte();
					auto last_status_byte_pin = pluck_device->getLastStatusbytePin(status_byte);

					if (last_status_byte_pin != nullptr) {  // Key found

						if (*last_status_byte_pin == pluck_pin) {
							pin_it = midiPins.erase(pin_it);
							++(play_reporting.total_redundant);
						} else {
							pluck_device->setLastStatusbyteOnPin(status_byte, &pluck_pin);
							++pin_it; // Only increment if no removal
						}
					} else {
						pluck_device->setLastStatusbyteOnPin(status_byte, &pluck_pin);
						++pin_it; // Only increment if no removal
					}
				}
				break;

				default:    // Includes Controle Change and Program Change 0xC0 (Never considered redundant!)
					++pin_it; // Only increment if no removal
				break;
			}
		}
	}

	
	void sanitizeTalkiePins(std::list<TalkiePin>& talkiePins) {

		clockedTalkiePins.sort();	// Makes sure pins are sorted first

        #ifdef DEBUGGING
        std::cout << "\t\tSanitizing Talkie pins" << std::endl;
        #endif

		// remove redundant pins
		for (auto pin_it = talkiePins.begin(); pin_it != talkiePins.end(); ++pin_it) {

			// Auxiliary variables
			TalkiePin &pluck_pin = *pin_it;	// Just an handy conversion
			TalkieDevices* pluck_devices = pluck_pin.getDevices();

			// Starts by removing any pin WITHOUT a Pluck Device (Safe Code)
			if (pluck_devices == nullptr) {
				pin_it = talkiePins.erase(pin_it);
				++(play_reporting.total_redundant);
				++(play_reporting.total_unconnected);
				continue;	// Applies to the `for` loop (`switch` has no `continue`)
			}
		}
		
        #ifdef DEBUGGING
        std::cout << "\t\tSanitized Talkie pins" << std::endl;
        #endif
	}


	void openMidiPorts(std::list<MidiPin>& midiPins) {

		for (auto pin_it = midiPins.begin(); pin_it != midiPins.end(); ++pin_it) {
			
			//
			// Where the Device Port is connected/opened (Main reason for errors)
			//
			auto port_opening_start = std::chrono::steady_clock::now();

			// Auxiliary variables
			MidiPin &pluck_pin = *pin_it;	// Just an handy conversion
			MidiDevice* pluck_device = pluck_pin.getDevice();

			pluck_device->openPort();	// If already opened it does nothing (NO repeated openings)

			auto port_opening_finish = std::chrono::steady_clock::now();
			auto port_processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(port_opening_finish - port_opening_start);
			play_reporting.ports_opening += port_processing_time.count();
		}
	}


public:

	void preparePins() {

		if (!prerollMidiPins.empty()) {

			prerollMidiPins.sort();	// Makes sure pins are sorted first

			const uint32_t max_position = prerollMidiPins.back().getPositionTicks();
			clocking.setPrerollLengthTicks(max_position);

			for (auto& pin : prerollMidiPins) {
				pin.setPositionTicks(max_position - pin.getPositionTicks());
			}

			sanitizeMidiPins(prerollMidiPins);	// Already includes `sort()`
			
			for (auto& single_midi_device : existing_midi_devices) {
				single_midi_device.clearLastPins();
			}

			openMidiPorts(prerollMidiPins);
		}

		sanitizeMidiPins(clockedMidiPins);
		openMidiPorts(clockedMidiPins);

		if (!prerollTalkiePins.empty()) {

			prerollTalkiePins.sort();	// Makes sure pins are sorted first

			const uint32_t max_position = prerollTalkiePins.back().getPositionTicks();
			clocking.setPrerollLengthTicks(max_position);

			for (auto& pin : prerollTalkiePins) {
				pin.setPositionTicks(max_position - pin.getPositionTicks());
			}

			sanitizeTalkiePins(prerollTalkiePins);	// Already includes `sort()`
		}

		sanitizeTalkiePins(clockedTalkiePins);

		if (!prerollTalkiePins.empty() || !clockedTalkiePins.empty()) {

			// Start the single TalkieSender
			talkie_sender.start();

			// Share it with all TalkieDevices
			for (auto& single_talkie_devices : existing_talkie_devices) {
				single_talkie_devices.setTalkieSender(&talkie_sender);
			}
		}

		#ifdef DEBUGGING
		debugging_now = std::chrono::steady_clock::now();
		auto completion_time = std::chrono::duration_cast<std::chrono::microseconds>(debugging_now - debugging_last);
		long long completion_time_us = completion_time.count();
		std::cout << "\t\tSORTING FULLY PROCESSED IN: " << completion_time_us << " microseconds" << std::endl;
		debugging_last = std::chrono::steady_clock::now();
		#endif
	}


	void addClockingTransportPins(bool rec_transport = false) {
		play_reporting.total_generated += clocking.addClockAndTransportMessagesToPlay(&clockedMidiPins, rec_transport);
	}


	int applyTime_ms() {

		for (auto& pin : prerollMidiPins)
			prerollPlayerPins.push_back(&pin);

		for (auto& pin : clockedMidiPins)
			clockedPlayerPins.push_back(&pin);

		for (auto& pin : prerollTalkiePins)
			prerollPlayerPins.push_back(&pin);

		for (auto& pin : clockedTalkiePins)
			clockedPlayerPins.push_back(&pin);

		#ifdef DEBUGGING

		int error = clocking.applyTime_ms(&prerollPlayerPins, &clockedPlayerPins);
		debugging_now = std::chrono::steady_clock::now();
		auto completion_time = std::chrono::duration_cast<std::chrono::microseconds>(debugging_now - debugging_last);
		long long completion_time_us = completion_time.count();
		std::cout << "\t\tSETTING TIME MS IN: " << completion_time_us << " microseconds" << std::endl;
		debugging_last = std::chrono::steady_clock::now();
		return error;

		#else

		return clocking.applyTime_ms(&prerollPlayerPins, &clockedPlayerPins);

		#endif
	}

	
	void addMtcPins(int mtc_fps = 30) {
		size_t added_messages = 0;


		if (clocking.getClockedLengthTicks() > 0) {

			const double totalDurationMs = clocking.getClockedLengthTime_ms();
			double ms_per_quarter_frame = 1000.0 / 120.0;
			int fps_type = 3;
			int fps_value = 30;

			switch (mtc_fps) {
				case 24:  fps_type = 0; fps_value = 24; ms_per_quarter_frame = 1000.0 / (24.0 * 4.0); break;
				case 25:  fps_type = 1; fps_value = 25; ms_per_quarter_frame = 1000.0 / (25.0 * 4.0); break;
				case 29:  fps_type = 2; fps_value = 30; ms_per_quarter_frame = 1000.0 / (29.97 * 4.0); break;
				case 30:  
				default:  fps_type = 3; fps_value = 30; ms_per_quarter_frame = 1000.0 / (30.0 * 4.0); break;
			}

			uint8_t fullFrameHourByte = 0x00 | (fps_type << 5);

			// const by reference (&)
			const std::unordered_set<MidiDevice*>& mtc_devices = clocking.getMTCDevices();

			const unsigned char clock_start_priority 	= messagePriority(system_clock_start);
			const unsigned char clock_timing_priority 	= messagePriority(system_timing_clock);

			// MTC Devices
			for (const auto& device : mtc_devices) {

				//
				// Where the Device Port is connected/opened (Main reason for errors)
				//
				auto port_opening_start = std::chrono::steady_clock::now();

				bool opened_port = device->openPort();	// If already opened it does nothing (NO repeated openings)

				auto port_opening_finish = std::chrono::steady_clock::now();
				auto port_processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(port_opening_finish - port_opening_start);
				play_reporting.ports_opening += port_processing_time.count();

				if (opened_port) {	// No need to add pins for unopened Midi Ports

					// =========================================================================
					// 1. SEND BIG MESSAGE ONLY ONCE (At tick zero, before the loop)
					// =========================================================================

					// Needs to be explicit concerning the `std::vector<uint8_t>`
					mtcMidiPins.emplace_back(0.0, device,
						std::vector<uint8_t>{ 0xF0, 0x7F, 0x7F, 0x01, 0x01, fullFrameHourByte, 0x00, 0x00, 0x00, 0xF7 },
						clock_start_priority
					);
					added_messages++;

					// =========================================================================
					// 2. AFTERWARDS, KEEPS SENDING ONLY THE SHORT MESSAGES (120 per second)
					// =========================================================================
					int totalQuarterFrames = static_cast<int>(std::floor(totalDurationMs / ms_per_quarter_frame));

					for (int qfCount = 0; qfCount <= totalQuarterFrames; ++qfCount) {
						int index = qfCount % 8;
						int totalFramesInTrack = qfCount / 4;

						// =========================================================================
						// *** CHANGED: 29.97 DROP-FRAME TIME CODE CALCULATION ***
						// =========================================================================
						int frame;
						int totalSeconds;
						int second;
						int totalMinutes;
						int minute;
						int hour;

						if (mtc_fps == 29) {
							// *** 29.97 DF: two frame numbers are skipped at the start of
							// *** every minute except minutes 00, 10, 20, 30, 40 and 50.
							int tenMinuteBlocks = totalFramesInTrack / 17982;
							int remainingFrames = totalFramesInTrack % 17982;

							int droppedFrames = tenMinuteBlocks * 18;

							if (remainingFrames >= 1800) {
								droppedFrames += 2 * ((remainingFrames - 1800) / 1798 + 1);
							}

							int timecodeFrames = totalFramesInTrack + droppedFrames;

							frame = timecodeFrames % 30;
							totalSeconds = timecodeFrames / 30;
							second = totalSeconds % 60;
							totalMinutes = totalSeconds / 60;
							minute = totalMinutes % 60;
							hour = totalMinutes / 60;
						}
						else {
							// *** UNCHANGED: NORMAL NON-DROP-FRAME CALCULATION ***
							frame  = totalFramesInTrack % fps_value;
							totalSeconds = totalFramesInTrack / fps_value;
							second = totalSeconds % 60;
							totalMinutes = totalSeconds / 60;
							minute = totalMinutes % 60;
							hour   = totalMinutes / 60;
						}
						// =========================================================================
						// *** END OF CHANGED SECTION ***
						// =========================================================================

						uint8_t dataNibble = 0;
						switch (index) {
							case 0: dataNibble = frame & 0x0F; break;
							case 1: dataNibble = (frame >> 4) & 0x0F; break;
							case 2: dataNibble = second & 0x0F; break;
							case 3: dataNibble = (second >> 4) & 0x0F; break;
							case 4: dataNibble = minute & 0x0F; break;
							case 5: dataNibble = (minute >> 4) & 0x0F; break;
							case 6: dataNibble = hour & 0x0F; break;
							case 7: dataNibble = ((hour >> 4) & 0x01) | ((fps_type & 0x03) << 1); break;
						}
						uint8_t dataByte = (index << 4) | (dataNibble & 0x0F);

						double triggerTimeMs = qfCount * ms_per_quarter_frame;

						// HERE: Only 2 bytes are sent with an interval of 8.33ms
						mtcMidiPins.emplace_back(triggerTimeMs, device, std::vector<uint8_t>{0xF1, dataByte}, clock_timing_priority);
						added_messages++;
					}
				}
			}
			if (!mtcMidiPins.empty()) {
				play_reporting.total_generated += added_messages;

				for (auto& pin : mtcMidiPins)
					clockedPlayerPins.push_back(&pin);

				// Sorts pins by their actual position, not by pointer address
				auto comparePins = [](const PlayerPin* a, const PlayerPin* b) {
					double a_time_ms = (*a).getTime_ms();
					double b_time_ms = (*b).getTime_ms();
					if (a_time_ms != b_time_ms)
						return a_time_ms < b_time_ms;
					return (*a).getPriority() < (*b).getPriority();
				};

				clockedPlayerPins.sort(comparePins);
			}
		}
	}


	void reportProcessing(bool verbose) {
		if (verbose) {
			auto data_processing_finish = std::chrono::steady_clock::now();
			auto data_processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(data_processing_finish - data_processing_start);
			play_reporting.json_processing = data_processing_time.count();
			size_t real_processing_json_time = 0;
			if (play_reporting.json_processing > play_reporting.ports_opening) {
				real_processing_json_time = play_reporting.json_processing - play_reporting.ports_opening;
			}

			// Where the report is finally done
			std::cout << "Data stats report:" << std::endl;
			std::cout << "\tMidi Messages processing time (ms):       " << std::setw(10) << real_processing_json_time << std::endl;
			std::cout << "\tMidi Ports opening time (ms):             " << std::setw(10) << play_reporting.ports_opening << std::endl;
			std::cout << "\tSingle loop length (beats):               " << std::setw(10) << clocking.getClockedLengthTicks() / TICKS_PER_BEAT << std::endl;
			std::cout << "\tTotal validated Midi Messages (accepted): " << std::setw(10) << play_reporting.total_validated << std::endl;
			if (play_reporting.total_incorrect > 0) {
				std::cout << "\tTotal incorrect Midi Messages (excluded): " << std::setw(10) << play_reporting.total_incorrect << std::endl;
			}
			if (play_reporting.total_unconnected > 0) {
				std::cout << "\tTotal unconnected Midi Messages (excluded): " << std::setw(8) << play_reporting.total_unconnected << std::endl;
			}
			if (play_reporting.total_redundant > 0) {
				std::cout << "\tTotal redundant Midi Messages (excluded): " << std::setw(10) << play_reporting.total_redundant << std::endl;
			}
			if (play_reporting.total_generated > 0) {
				std::cout << "\tTotal generated Midi Messages (included): " << std::setw(10) << play_reporting.total_generated << std::endl;
			}
			size_t total_pins = prerollPlayerPins.size() + clockedPlayerPins.size();
			std::cout << "\tTotal resultant Midi Messages (included): " << std::setw(10) << total_pins << std::endl;
		}
	}


	void printPlayingTime(int loops, bool verbose) {
		if (verbose) {
			if (prerollPlayerPins.empty() && clockedPlayerPins.empty()) {
				std::cout << "The playlist will NOT be played due to no resultant pins." << std::endl;
			} else {
				double prerollLengthTime_ms = clocking.getPrerollLengthTime_ms();
				double clockedLengthTime_ms = clocking.getClockedLengthTime_ms();
				size_t duration_time_sec = std::round((prerollLengthTime_ms + clockedLengthTime_ms) * loops / 1000);
				if (loops == 1) {
					std::cout << "The playlist will now be played in 1 loop for "
					<< duration_time_sec / 60 << " minutes and " << duration_time_sec % 60 << " seconds..." << std::endl;
				} else {
					std::cout << "The playlist will now be played in " << loops << " loops for "
					<< duration_time_sec / 60 << " minutes and " << duration_time_sec % 60 << " seconds..." << std::endl;
				}
			}
		}
	}


private:
	void playPins(std::list<PlayerPin*>& playerPins, uint32_t lengthTicks, double lengthTime_ms,
    	const std::chrono::steady_clock::time_point& chrono_start, const double position_time_ms) {

		uint32_t position_ticks = 0;

		// Loop through the list
		for (auto pin_it = playerPins.begin(); pin_it != playerPins.end(); ++pin_it) {

			PlayerPin* pin = *pin_it;	// Makes pin a single level pointer

			// Auxiliary variables
			uint32_t pin_ticks = pin->getPositionTicks();

			// Pin position time
			long long next_pin_time_us = std::round(
				(position_time_ms + pin->getTime_ms() + play_reporting.total_drag) * 1000
			);

			if (pin_ticks > position_ticks || pin->isAnMtcPin()) {    // MTC messages always at 0

				auto chrono_now = std::chrono::steady_clock::now();
				auto chrono_elapsed_time = std::chrono::duration_cast<std::chrono::microseconds>(
					chrono_now - chrono_start
				);
				long long elapsed_time_us = chrono_elapsed_time.count();
				long long sleep_time_us = next_pin_time_us > elapsed_time_us
					? next_pin_time_us - elapsed_time_us : 0;

				if (sleep_time_us > 0)
					highResolutionSleep(sleep_time_us);

				#ifdef DEBUGGING
				if (next_pin_time_us - elapsed_time_us < 0) {
					std::cout << "\n\t\tNEGATIVE SLEEP TIME OF: " << next_pin_time_us - elapsed_time_us;
					std::cout << "\t\tIS MTC: " << pin->isAnMtcPin() << std::endl;
				}
				#endif

				if (!pin->isAnMtcPin()) {
					position_ticks = pin_ticks;
				}
			}

			auto pluck_time = std::chrono::steady_clock::now() - chrono_start;
			pin->pluckTooth();

			auto pluck_time_us = static_cast<double>(
				std::chrono::duration_cast<std::chrono::microseconds>(pluck_time).count()
			);
			double delay_time_ms = (pluck_time_us - next_pin_time_us) / 1000;
			pin->addDelayTime(delay_time_ms);

			#ifdef DEBUGGING
			if (delay_time_ms < 0) {
				std::cout << "\t\tNEGATIVE DELAY OF: " << delay_time_ms;
				std::cout << "\t\tIS MTC: " << pin->isAnMtcPin() << std::endl;
			}
			#endif

			// Process drag if existent
			if (delay_time_ms > DRAG_DURATION_MS) {
				play_reporting.total_drag += delay_time_ms - DRAG_DURATION_MS;
			}
		}

		if (lengthTicks > position_ticks) {

			// Finish position time
			long long finish_time_us = std::round(
				(position_time_ms + lengthTime_ms + play_reporting.total_drag) * 1000
			);

			auto playing_now = std::chrono::steady_clock::now();
			auto elapsed_time = std::chrono::duration_cast<std::chrono::microseconds>(
				playing_now - chrono_start
			);
			long long elapsed_time_us = elapsed_time.count();
			long long sleep_time_us = finish_time_us > elapsed_time_us
				? finish_time_us - elapsed_time_us : 0;

			if (sleep_time_us > 0)
				highResolutionSleep(sleep_time_us);
		}
	}


public:
	
	void loopPlaylist(int loops) {

		if (!prerollPlayerPins.empty() || !clockedPlayerPins.empty()) {

			const uint32_t prerollLengthTicks = clocking.getPrerollLengthTicks();
			const double prerollLengthTime_ms = clocking.getPrerollLengthTime_ms();
			
			const uint32_t clockedLengthTicks = clocking.getClockedLengthTicks();
			const double clockedLengthTime_ms = clocking.getClockedLengthTime_ms();

			const double fullLengthTime_ms = prerollLengthTime_ms + clockedLengthTime_ms;
			
			const std::chrono::steady_clock::time_point chrono_start = std::chrono::steady_clock::now();

			for (int loop_i = 0; loop_i < loops; ++loop_i) {

				if (prerollLengthTicks > 0) {
					double position_time_ms = fullLengthTime_ms * loop_i;
					playPins(prerollPlayerPins, prerollLengthTicks, prerollLengthTime_ms, chrono_start, position_time_ms);

					position_time_ms += prerollLengthTime_ms;
					playPins(clockedPlayerPins, clockedLengthTicks, clockedLengthTime_ms, chrono_start, position_time_ms);

				} else {
					double position_time_ms = clockedLengthTime_ms * loop_i;
					playPins(clockedPlayerPins, clockedLengthTicks, clockedLengthTime_ms, chrono_start, position_time_ms);
				}
			}
		}
	}


	void reportPlaying(bool verbose) {

		if (verbose) {

			size_t total_pins = prerollPlayerPins.size() + clockedPlayerPins.size();

			if (total_pins > 0) {	// Avoids division by 0 with `clockedMidiPins.size() == 0`

				for (auto &player_pin : prerollPlayerPins) {
					auto delay_time_ms = player_pin->getDelayTime();
					play_reporting.total_delay += delay_time_ms;
					if (delay_time_ms > play_reporting.maximum_delay) {
						play_reporting.maximum_delay = delay_time_ms;
					}
				}

				for (auto &player_pin : clockedPlayerPins) {
					auto delay_time_ms = player_pin->getDelayTime();
					play_reporting.total_delay += delay_time_ms;
					if (delay_time_ms > play_reporting.maximum_delay) {
						play_reporting.maximum_delay = delay_time_ms;
					}
				}

				play_reporting.minimum_delay = play_reporting.maximum_delay;
				play_reporting.average_delay = play_reporting.total_delay / total_pins;

				for (auto &player_pin : prerollPlayerPins) {
					auto delay_time_ms = player_pin->getDelayTime();
					if (delay_time_ms < play_reporting.minimum_delay) {
						play_reporting.minimum_delay = delay_time_ms;
					}
					play_reporting.sd_delay += std::pow(delay_time_ms - play_reporting.average_delay, 2);
				}

				for (auto &player_pin : clockedPlayerPins) {
					auto delay_time_ms = player_pin->getDelayTime();
					if (delay_time_ms < play_reporting.minimum_delay) {
						play_reporting.minimum_delay = delay_time_ms;
					}
					play_reporting.sd_delay += std::pow(delay_time_ms - play_reporting.average_delay, 2);
				}

				play_reporting.sd_delay /= total_pins;
				play_reporting.sd_delay = std::sqrt(play_reporting.sd_delay);
			}

			std::cout << "Midi devices disconnected:" << std::endl;
			// Disconnect midi devices
			for (auto &single_midi_device : existing_midi_devices) {
				single_midi_device.closePort();
			}

			// Where the report is finally done
			std::cout << "Play stats report:" << std::endl;
			// Set fixed floating-point notation and precision
			std::cout << std::fixed << std::setprecision(3);
			std::cout << "\tTotal drag (ms):      " << std::setw(34) << play_reporting.total_drag << " \\" << std::endl;
			std::cout << "\tCumulative delay (ms):" << std::setw(34) << play_reporting.total_delay << " /" << std::endl;
			std::cout << "\tMaximum delay (ms): " << std::setw(36) << play_reporting.maximum_delay << " \\" << std::endl;
			std::cout << "\tMinimum delay (ms): " << std::setw(36) << play_reporting.minimum_delay << " /" << std::endl;
			std::cout << "\tAverage delay (ms): " << std::setw(36) << play_reporting.average_delay << " \\" << std::endl;
			std::cout << "\tStandard deviation of delays (ms):" << std::setw(36 - 14) << play_reporting.sd_delay << " /"  << std::endl;
		}
	}

};



#endif // MIDI_JSON_PLAYER_HPP


/*
    Voice Message           Status Byte      Data Byte1          Data Byte2
    -------------           -----------   -----------------   -----------------
    Note off                      8x      Key number          Note Off velocity
    Note on                       9x      Key number          Note on velocity
    Polyphonic Key Pressure       Ax      Key number          Amount of pressure
    Control Change                Bx      Controller number   Controller value
    Program Change                Cx      Program number      None
    Channel Pressure              Dx      Pressure value      None            
    Pitch Bend                    Ex      MSB                 LSB
    Song Position Ptr             F2      0                   0

    System Real-Time Message         Status Byte 
    ------------------------         -----------
    Timing Clock                         F8
    Start Sequence                       FA
    Continue Sequence                    FB
    Stop Sequence                        FC
    Active Sensing                       FE
    System Reset                         FF


	Action			MMC	SysEx
	Stop			F0 7F 7F 06 01 F7
	Play			F0 7F 7F 06 02 F7
	Deferred Play	F0 7F 7F 06 03 F7
	Fast Forward	F0 7F 7F 06 04 F7
	Rewind			F0 7F 7F 06 05 F7
	Record Strobe	F0 7F 7F 06 06 F7
	Record Exit		F0 7F 7F 06 07 F7
	Pause			F0 7F 7F 06 09 F7
	Locate			F0 7F 7F 06 44 … F7


    SysEx Message                    Status Byte 
    ------------------------         -----------
    0xF0: SysEx Start
    <Data Bytes>: Manufacturer ID + Command + Data
    0xF7: SysEx End

    self_playlist.append(
        {
            ...,
            "midi_message": {
                "status_byte": 0xF0,    # Start of SysEx
                "data_bytes": [0x7F, 0x7F, 0x06, 0x01],  # Universal Stop command
                "end_byte": 0xF7,       # End of SysEx
                "device": devices
            }
        }
    )


*/

