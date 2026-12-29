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

#ifndef TEMPO_CLOCKING_HPP
#define TEMPO_CLOCKING_HPP

#include "MidiDevice.hpp"
#include "MidiPin.hpp"

#include <list>
#include <unordered_set>


inline unsigned char messagePriority(unsigned char message_action, unsigned char data_byte_1 = 0) {

	// Where the Priority is set
	switch (message_action) {
		case action_note_off: 			return 0x40;     	// High priority 4 for Off
		case action_note_on: 			return 0x60;       	// Low priority 6 for On
		case action_control_change:
			switch (data_byte_1) {
				case 0:	// 0 -  Bank Select (MSB) / 32 - Bank Select (LSB)
				case 32:				return 0x10;		// Very high priority 1.0 (Equivalent to Program Change)
				case 123:				return 0x90;		// Low priority 9 (123 - All notes off (0x7B))
				default:				return 0x50;		// Average priority 5 (common CC messages) (between note on and off)
			}
		case action_pitch_bend: 		return 0x50;        // Average priority 5
		case action_key_pressure: 		return 0x80;        // Low priority 8 (After Key Pressing, Note On)
		case action_channel_pressure:	return 0x80;       	// Low priority 8
		case action_program_change: 	return 0x11;        // Very high priority 1.1

		case system_clock_start:		return 0x32;		// Start clock message with High Priority 3.2
		case system_timing_clock:		return 0x33;		// Clock message with High Priority 3.3
		case system_clock_stop:			return 0xB2;		// Stop clock message with Lowest priority 11.2
		case system_song_pointer:		return 0xB3;		// Song position message with Lowest priority 11.3

		// Any other message action, lowest priority given
		default: 						return 0xFF;
	}
}


	
class Tempo {
    const int16_t _bpm_10;
    const uint32_t _ticks;
    double time_ms = 0.0;   // associates a time_ms for each Tempo in order to interpolate afterwards

public:

    // ── canonical constructor ──
    Tempo(int16_t bpm_10, uint32_t position_ticks)
        : _bpm_10(bpm_10), _ticks(position_ticks) {}


    int16_t getBPM_10() const {
        return _bpm_10;
    }


    uint32_t getPositionTicks() const {
        return _ticks;
    }


	void setTime_ms(double time_milliseconds) {
		time_ms = time_milliseconds;
	}

    double getTime_ms() const {
        return time_ms;
    }


    bool operator< (const Tempo& t) const { return _ticks <  t._ticks; }
};



// Remembers where the last accumulation stopped, so the next call
// only sums the ticks between here and the requested tick.
struct RampCursor {
    uint32_t position_ticks = 0;     // cursor position: the last tick accumulated
    uint32_t left_ticks 	= 0;     // tick of the segment's left marker
    double   time_ms    	= 0.0;   // absolute time (ms) at that cursor position
    double   bpm        	= 0.0;   // BPM (in bpm_10 units) at the cursor position
    double   bpm_slope  	= 0.0;   // BPM change per tick across the segment


	void updateCursor(const Tempo& left, const Tempo& right) {
		uint32_t right_ticks = right.getPositionTicks();  // tick of the segment's right marker

		left_ticks = left.getPositionTicks();             // tick of the segment's left marker
		position_ticks       = left_ticks;                          // cursor starts at the left marker
		time_ms    = left.getTime_ms();                   // absolute time (ms) at the left marker
		bpm        = (double)left.getBPM_10();            // BPM at the left marker, in bpm_10 units

		uint32_t N = right_ticks - left_ticks;            // N = number of ticks in the segment
		bpm_slope  = ((double)right.getBPM_10() - bpm) / (double)N;  // BPM change per tick
	}


    // Advance the cursor up to `target_ticks`, summing 625/BPM per tick.
    // Each step adds the duration of one tick and moves the BPM one step along the ramp.
    //   625.0 = 60000 ms/min ÷ 960 ticks/beat ÷ 10 (the bpm_10 scale)
    // Returns the absolute time (ms) at `target_ticks`.
    double moveCursor(uint32_t target_ticks) {
        while (position_ticks < target_ticks) {
            bpm     += bpm_slope;            // BPM at the tick being added
            time_ms += 625.0 / bpm;          // duration of that tick, in ms
            ++position_ticks;                          // advance the cursor
        }
        return time_ms;
    }
};



class Clocking {
	
    uint32_t _clocked_length_ticks = 0;
    double _clocked_length_time_ms = 0.0;
	uint32_t _preroll_length_ticks = 0;
	double _preroll_length_time_ms = 0.0;
	std::list<Tempo> _tempos;
	// Single devices, avoids redundant clocking
    std::unordered_set<MidiDevice*> _clocked_devices;
    std::unordered_set<MidiDevice*> _transport_devices;
    std::unordered_set<MidiDevice*> _mmc_devices;
    std::unordered_set<MidiDevice*> _mtc_devices;
	mutable RampCursor _ramp_cursor;


	static double extrapolateAbsoluteTime_ms(const Tempo& tempo, uint32_t ticks) {
		uint32_t tempo_ticks = tempo.getPositionTicks();
		double left_time_ms = tempo.getTime_ms();
		if (ticks > tempo_ticks) {
			int16_t tempo_bpm_10 = tempo.getBPM_10();
			return left_time_ms + (double)(ticks - tempo_ticks) * 625.0 / (double)tempo_bpm_10;
		}
		return left_time_ms;
	}


	// Most compatible method for varying BPMs
	double interpolateAbsoluteTime_ms(const Tempo& left, const Tempo& right, uint32_t ticks) const {

		uint32_t left_ticks  = left.getPositionTicks();
		uint32_t right_ticks = right.getPositionTicks();

		if (ticks > left_ticks && left_ticks < right_ticks && ticks <= right_ticks) {
			// Update cursor (`_ramp_cursor.tick > ticks` because cursor can't move backwards)
			if (_ramp_cursor.position_ticks <= left_ticks || _ramp_cursor.position_ticks > ticks) {
				_ramp_cursor.updateCursor(left, right);
			}
			// Move cursor
			return _ramp_cursor.moveCursor(ticks);
		}
		return left.getTime_ms();
	}


	std::list<Tempo>::const_iterator pickLeftTempo_it(
			std::list<Tempo>::const_iterator left_tempo_it,
			uint32_t at_position_ticks
		) const {

		// Picks the left tempo iterator
		for (auto tempo_it = std::next(left_tempo_it); ; ++tempo_it) {
			if (tempo_it == _tempos.end() || tempo_it->getPositionTicks() > at_position_ticks) {	// It's the pin that one needs to keep up
				return std::prev(tempo_it);
			}
		}
		return left_tempo_it;
	}

public:

	// First to run
	void setClockedLengthTicks(uint32_t num, uint32_t den) {
		if (den == 1) {	// Measures have an integer amount of Beats
			_clocked_length_ticks = getTicksFromBeats(num, den);
		}
	}


	uint32_t getClockedLengthTicks() const {
		return _clocked_length_ticks;
	}


	double getClockedLengthTime_ms() const {
		return _clocked_length_time_ms;
	}


	void setPrerollLengthTicks(uint32_t preroll_length_ticks) {
		_preroll_length_ticks = preroll_length_ticks;
	}


	uint32_t getPrerollLengthTicks() const {
		return _preroll_length_ticks;
	}


	double getPrerollLengthTime_ms() const {
		return _preroll_length_time_ms;
	}


	void addTempo(int16_t bpm_10, uint32_t num, uint32_t den) {
		if (bpm_10 > 0 && den > 0) {
			_tempos.emplace_back(bpm_10, getTicksFromBeats(num, den));
		}
	}


	void addClockedDevice(MidiDevice* midi_device) {
		_clocked_devices.insert(midi_device);
		#ifdef DEBUGGING
        std::cout << "\n\t\tADDED CLOCKED DEVICE" << std::endl;
		#endif
	}


	void addTransportDevice(MidiDevice* midi_device) {
		_transport_devices.insert(midi_device);
		#ifdef DEBUGGING
        std::cout << "\n\t\tADDED TRANSPORT DEVICE" << std::endl;
		#endif
	}


	void addMMCDevice(MidiDevice* midi_device) {
		_mmc_devices.insert(midi_device);
		#ifdef DEBUGGING
        std::cout << "\n\t\tADDED MMC DEVICE" << std::endl;
		#endif
	}


	void addMTCDevice(MidiDevice* midi_device) {
		_mtc_devices.insert(midi_device);
		#ifdef DEBUGGING
        std::cout << "\n\t\tADDED MTC DEVICE" << std::endl;
		#endif
	}


	const std::unordered_set<MidiDevice*>& getMTCDevices() const {
		return _mtc_devices;
	}


	/// @brief Exclusive for MidiPin
	/// @param clockedMidiPins 
	/// @param rec_transport 
	/// @return 
	size_t addClockAndTransportMessagesToPlay(std::list<MidiPin> *clockedMidiPins, bool rec_transport = false) const {
		size_t added_messages = 0;
		// _clocked_length_ticks is a multiple of TICKS_PER_CLOCK, beats multiples
		const size_t total_clock_pins = _clocked_length_ticks / TICKS_PER_CLOCK;

		if (total_clock_pins > 0) {
			
			const unsigned char clock_start_priority 	= messagePriority(system_clock_start);
			const unsigned char clock_timing_priority 	= messagePriority(system_timing_clock);
			const unsigned char clock_stop_priority 	= messagePriority(system_clock_stop);
			const unsigned char song_pointer_priority 	= messagePriority(system_song_pointer);
			// Clocked Devices
			for (const auto& device : _clocked_devices) {
				// New Start clock message with High Priority 3.2 (Let's messages like Program Change go first)
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device,
					std::vector<uint8_t>{ system_clock_start }, clock_start_priority);

				for (size_t pin_i = 1; pin_i < total_clock_pins; pin_i++) {
					// New clock message with High Priority 3.3 (Let's messages like Program Change go first)
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * pin_i), device,
						std::vector<uint8_t>{ system_timing_clock }, clock_timing_priority);
					added_messages++;
				}
				// New Stop clock message with Lowest priority 11.2
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device,
					std::vector<uint8_t>{ system_clock_stop }, clock_stop_priority);
				// New Stop clock message with Lowest priority 11.3
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device,
					std::vector<uint8_t>{ system_song_pointer, 0, 0 }, song_pointer_priority);
				added_messages += 3;	// for Start, Stop and Pointer messages
			}

			// Transport CC Messages
			const std::vector<unsigned char> cc_play_button_down 		= { action_control_change, mmc_cc_play, 127 };
			const std::vector<unsigned char> cc_play_button_up 			= { action_control_change, mmc_cc_play, 0 };
			const std::vector<unsigned char> cc_stop_button_down 		= { action_control_change, mmc_cc_stop, 127 };
			const std::vector<unsigned char> cc_stop_button_up 			= { action_control_change, mmc_cc_stop, 0 };
			const std::vector<unsigned char> cc_rec_button_down 		= { action_control_change, mmc_cc_rec, 127 };
			const std::vector<unsigned char> cc_rec_button_up 			= { action_control_change, mmc_cc_rec, 0 };
			const std::vector<unsigned char> cc_rewind_button_down 		= { action_control_change, mmc_cc_rewind, 127 };
			const std::vector<unsigned char> cc_rewind_button_up 		= { action_control_change, mmc_cc_rewind, 0 };
			for (const auto& device : _transport_devices) {
				if (rec_transport) {
					// MMC - Rec - New Start MMC message with High Priority 3.0 (Let's messages like Program Change go first)
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device, cc_rec_button_down, clock_start_priority - 1);
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device, cc_rec_button_up, clock_start_priority - 1);
				} else {
					// MMC - Play - New Start MMC message with High Priority 3.0 (Let's messages like Program Change go first)
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device, cc_play_button_down, clock_start_priority - 1);
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device, cc_play_button_up, clock_start_priority - 1);
				}
				// MMC - Stop - New Stop MMC message with Lowest priority 11.4
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device, cc_stop_button_down);
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device, cc_stop_button_up);
				// MMC - Rewind - New Reposition MMC message with Lowest priority 11.5
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device, cc_rewind_button_down);
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device, cc_rewind_button_up);
				added_messages += 3 * 2;
			}
			
			// Transport MMC Messages
			for (const auto& device : _mmc_devices) {
				if (rec_transport) {
					// MMC - Rec - New Start MMC message with High Priority 3.0 (Let's messages like Program Change go first)
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device,
						std::vector<uint8_t>{ system_sysex_start, 0x7F, 0x7F, 0x06, 0x06, system_sysex_end },
						clock_start_priority - 1);
				} else {
					// MMC - Play - New Start MMC message with High Priority 3.0 (Let's messages like Program Change go first)
					clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * 0), device,
						std::vector<uint8_t>{ system_sysex_start, 0x7F, 0x7F, 0x06, 0x02, system_sysex_end },
						clock_start_priority - 1);
				}
				// MMC - Stop - New Stop MMC message with Lowest priority 11.4
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device,
					std::vector<uint8_t>{ system_sysex_start, 0x7F, 0x7F, 0x06, 0x01, system_sysex_end });
				// MMC - Rewind - New Reposition MMC message with Lowest priority 11.5
				clockedMidiPins->emplace_back((uint32_t)(TICKS_PER_CLOCK * total_clock_pins), device,
					std::vector<uint8_t>{ system_sysex_start, 0x7F, 0x7F, 0x06, 0x05, system_sysex_end });
				added_messages += 3;
			}
		}
		return added_messages;
	}



	/// @brief Common to Midi and Talkie pins (`PlayerPin`)
	/// @param prerollMidiPins 
	/// @param clockedMidiPins 
	/// @return 
	int applyTime_ms(std::list<MidiPin> *prerollMidiPins, std::list<MidiPin> *clockedMidiPins) {
    	if (_tempos.empty()) {
			// In this scenario all the pins ned to be removed or they will be triggered at the same time at 0 ms !
			prerollMidiPins->clear();
    		clockedMidiPins->clear();
			std::cerr << "[ERROR] No Tempos given (BPM)" << std::endl;
			return 33;
		}

		_tempos.sort();	// Guarantees the tempos are sorted by ticks first

		// Makes sure there is a `Tempo` at the origin (ticks == 0)
		auto first_tempo_it = _tempos.begin();
		uint32_t first_position_ticks = first_tempo_it->getPositionTicks();
		if (first_position_ticks > 0) {
			int16_t origin_bpm_10 = first_tempo_it->getBPM_10();
			_tempos.emplace_front(origin_bpm_10, 0);
		}

		for (auto tempo_it = std::next(_tempos.begin()); tempo_it != _tempos.end(); ++tempo_it) {
			auto previous_it = std::prev(tempo_it);
			uint32_t previous_ticks = previous_it->getPositionTicks();
			uint32_t tempo_ticks = tempo_it->getPositionTicks();
			if (tempo_ticks > previous_ticks) {	// Pins at zero maintain their precise `0.0` `time_ms` value
				if (tempo_it->getBPM_10() == previous_it->getBPM_10()) {
					tempo_it->setTime_ms(
						extrapolateAbsoluteTime_ms(*previous_it, tempo_ticks)
					);
				} else {
					tempo_it->setTime_ms(
						interpolateAbsoluteTime_ms(*previous_it, *tempo_it, tempo_ticks)
					);
				}
			} else {
				tempo_it->setTime_ms(
					previous_it->getTime_ms()
				);
			}
		}


		if (!prerollMidiPins->empty()) {

			prerollMidiPins->sort();	// Makes sure the pins are sorted first
			auto first_tempo_it = _tempos.begin();

			for (auto pin_it = prerollMidiPins->begin(); pin_it != prerollMidiPins->end(); ++pin_it) {

				uint32_t pin_ticks = pin_it->getPositionTicks();
				double pin_time_ms = extrapolateAbsoluteTime_ms(*first_tempo_it, pin_ticks);
				pin_it->setTime_ms(pin_time_ms);
			}
			_preroll_length_time_ms = extrapolateAbsoluteTime_ms(*first_tempo_it, _preroll_length_ticks);
		}


		clockedMidiPins->sort();	// Makes sure the pins are sorted first

		// To be compatible with the `pickLeftTempo_it` method
		std::list<Tempo>::const_iterator left_tempo_it = _tempos.begin();
		// Adds the cumulative Time
		uint32_t previous_pin_position_ticks = 0;
		double pin_time_ms = 0.0;	// The tick 0 one is by definition at 0.0
		for (auto pin_it = clockedMidiPins->begin(); pin_it != clockedMidiPins->end(); ++pin_it) {

			// Pins above the length of the clocking are removed
			uint32_t pin_ticks = pin_it->getPositionTicks();

			// Updates the pin_time_ms if needed
			if (pin_ticks > previous_pin_position_ticks) {
				// Picks the right left tempo
				left_tempo_it = pickLeftTempo_it(left_tempo_it, pin_ticks);
				if (std::next(left_tempo_it) == _tempos.end() || left_tempo_it->getBPM_10() == std::next(left_tempo_it)->getBPM_10()) {
					pin_time_ms = extrapolateAbsoluteTime_ms(*left_tempo_it, pin_ticks);
				} else {
					pin_time_ms = interpolateAbsoluteTime_ms(*left_tempo_it, *std::next(left_tempo_it), pin_ticks);
				}
				previous_pin_position_ticks = pin_ticks;
			}
			pin_it->setTime_ms(pin_time_ms);
		}
		// Sets the Clocking length time_ms
		if (_clocked_length_ticks <= previous_pin_position_ticks) {
			_clocked_length_time_ms = pin_time_ms;	// For `(_clocked_length_ticks <= previous_pin_position_ticks)`, the `time_ms` is merely informative and not expansive
		} else if (_clocked_length_ticks > 0) {	// At zero ticks the precise `0.0` value is already given
			// Picks the right left tempo
			left_tempo_it = pickLeftTempo_it(left_tempo_it, _clocked_length_ticks);
			if (std::next(left_tempo_it) == _tempos.end() || left_tempo_it->getBPM_10() == std::next(left_tempo_it)->getBPM_10()) {
				_clocked_length_time_ms = extrapolateAbsoluteTime_ms(*left_tempo_it, _clocked_length_ticks);
			} else {
				_clocked_length_time_ms = interpolateAbsoluteTime_ms(*left_tempo_it, *std::next(left_tempo_it), _clocked_length_ticks);
			}
		}
		return 0;
	}


	/// @brief Common to Midi and Talkie pins (`PlayerPin`)
	/// @param prerollPlayerPins
	/// @param clockedPlayerPins
	/// @return
	int applyTime_ms(std::list<PlayerPin*> *prerollPlayerPins, std::list<PlayerPin*> *clockedPlayerPins) {

		if (_tempos.empty()) {
			// In this scenario all the pins need to be removed or they will be triggered at the same time at 0 ms!
			prerollPlayerPins->clear();
			clockedPlayerPins->clear();
			std::cerr << "[ERROR] No Tempos given (BPM)" << std::endl;
			return 33;
		}

		_tempos.sort();    // Guarantees the tempos are sorted by ticks first

		// Makes sure there is a `Tempo` at the origin (ticks == 0)
		auto first_tempo_it = _tempos.begin();
		uint32_t first_position_ticks = first_tempo_it->getPositionTicks();

		if (first_position_ticks > 0) {
			int16_t origin_bpm_10 = first_tempo_it->getBPM_10();
			_tempos.emplace_front(origin_bpm_10, 0);
		}

		for (auto tempo_it = std::next(_tempos.begin()); tempo_it != _tempos.end(); ++tempo_it) {
			auto previous_it = std::prev(tempo_it);
			uint32_t previous_ticks = previous_it->getPositionTicks();
			uint32_t tempo_ticks = tempo_it->getPositionTicks();

			if (tempo_ticks > previous_ticks) {
				if (tempo_it->getBPM_10() == previous_it->getBPM_10()) {
					tempo_it->setTime_ms(
						extrapolateAbsoluteTime_ms(*previous_it, tempo_ticks)
					);
				} else {
					tempo_it->setTime_ms(
						interpolateAbsoluteTime_ms(*previous_it, *tempo_it, tempo_ticks)
					);
				}
			} else {
				tempo_it->setTime_ms(previous_it->getTime_ms());
			}
		}

		// Sorts pins by their actual position, not by pointer address
		auto comparePins = [](const PlayerPin* a, const PlayerPin* b) {
			return *a < *b;
		};

		if (!prerollPlayerPins->empty()) {

			prerollPlayerPins->sort(comparePins);
			auto first_tempo_it = _tempos.begin();

			for (auto pin_it = prerollPlayerPins->begin(); pin_it != prerollPlayerPins->end(); ++pin_it) {

				uint32_t pin_ticks = (*pin_it)->getPositionTicks();
				double pin_time_ms = extrapolateAbsoluteTime_ms(*first_tempo_it, pin_ticks);
				(*pin_it)->setTime_ms(pin_time_ms);
			}

			_preroll_length_time_ms = extrapolateAbsoluteTime_ms(*first_tempo_it, _preroll_length_ticks);
		}

		clockedPlayerPins->sort(comparePins);

		// To be compatible with the `pickLeftTempo_it` method
		std::list<Tempo>::const_iterator left_tempo_it = _tempos.begin();

		// Adds the cumulative Time
		uint32_t previous_pin_position_ticks = 0;
		double pin_time_ms = 0.0;    // The tick 0 one is by definition at 0.0

		for (auto pin_it = clockedPlayerPins->begin(); pin_it != clockedPlayerPins->end(); ++pin_it) {

			// Pins above the length of the clocking are removed
			uint32_t pin_ticks = (*pin_it)->getPositionTicks();

			// Updates the pin_time_ms if needed
			if (pin_ticks > previous_pin_position_ticks) {

				// Picks the right left tempo
				left_tempo_it = pickLeftTempo_it(left_tempo_it, pin_ticks);

				if (std::next(left_tempo_it) == _tempos.end() ||
					left_tempo_it->getBPM_10() == std::next(left_tempo_it)->getBPM_10()) {

					pin_time_ms = extrapolateAbsoluteTime_ms(*left_tempo_it, pin_ticks);

				} else {

					pin_time_ms = interpolateAbsoluteTime_ms(*left_tempo_it, *std::next(left_tempo_it), pin_ticks);
				}

				previous_pin_position_ticks = pin_ticks;
			}

			(*pin_it)->setTime_ms(pin_time_ms);
		}

		// Sets the Clocking length time_ms
		if (_clocked_length_ticks <= previous_pin_position_ticks) {

			_clocked_length_time_ms = pin_time_ms;

		} else if (_clocked_length_ticks > 0) {

			// Picks the right left tempo
			left_tempo_it = pickLeftTempo_it(left_tempo_it, _clocked_length_ticks);

			if (std::next(left_tempo_it) == _tempos.end() ||
				left_tempo_it->getBPM_10() == std::next(left_tempo_it)->getBPM_10()) {

				_clocked_length_time_ms = extrapolateAbsoluteTime_ms(*left_tempo_it, _clocked_length_ticks);

			} else {

				_clocked_length_time_ms = interpolateAbsoluteTime_ms(*left_tempo_it, *std::next(left_tempo_it), _clocked_length_ticks);
			}
		}

		return 0;
	}

	
	// beats_per_second	= (1 / 60) * BPM
	// seconds_per_ms   = 1,000
	// ticks_per_beat   = 960
	//
	// beats_per_ms = beats_per_second / seconds_per_ms = (1 / 60) * BPM / 1,000
	// ticks_per_ms = ticks_per_beat * beats_per_ms
	//		= 960 * (1 / 60) * BPM / 1,000
	//		= 960 / (1,000 * 60) * BPM
	//		= 0.016 * BPM
	//
	// ms_per_tick = 1 / ticks_per_ms
	//		= 1 / (960 * (1 / 60) * BPM / 1,000)
	//		= 60 * 1,000 / (960 * BPM)
	//		= 62.5 / BPM
};



#endif // TEMPO_CLOCKING_HPP