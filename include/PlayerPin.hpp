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

#ifndef PLAYER_PIN_HPP
#define PLAYER_PIN_HPP

#include <cstdint>



class PlayerPin {

protected:
    double time_ms = 0.0;   // Set afterwards based on the _position_beat
    uint32_t _ticks = 0;
    const unsigned char priority;
    // Auxiliary variable for the final loops playing!!
	bool mtc_pin = false;	// By default it isn't an MPC pin (without a tick)
    double delay_time_ms = 0.0;

public:
    PlayerPin(double time_ms,
              uint32_t ticks,
              double delay_time_ms,
			  const unsigned char priority = 0xFF)
        : time_ms(time_ms),
          _ticks(ticks),
          delay_time_ms(delay_time_ms),
          priority(priority)
    {}


    PlayerPin(uint32_t ticks, const unsigned char priority = 0xFF)
        : _ticks(ticks),
		  priority(priority)
    {}


    PlayerPin(double time_ms, const unsigned char priority = 0xFF)
        : time_ms(time_ms),
		  mtc_pin(true),	// If set by `time_ms`, then it is an MPC pin
		  priority(priority)
    {}


	PlayerPin(const PlayerPin& other)
		: time_ms(other.time_ms),			// Copy the time_ms
		_ticks(other._ticks),				// Copy the position ticks
		mtc_pin(other.mtc_pin),				// Makes sure mtc_pin flag is preserved
		delay_time_ms(other.delay_time_ms),	// Copy the delay_time_ms
		priority(other.priority)            // Copy the priority
	{ }


    virtual ~PlayerPin() = default;

	// Position ticks
    virtual void setPositionTicks(uint32_t ticks) {
        _ticks = ticks;
    }

    virtual uint32_t getPositionTicks() const {
		return _ticks;
	}


    virtual unsigned char getPriority() const {
        return this->priority;
    }


    // Position ms
    virtual void setTime_ms(double time_milliseconds) {
		time_ms = time_milliseconds;
	}

    virtual double getTime_ms() const {
		return time_ms;
	}


	bool isAnMtcPin() const {
		return mtc_pin;
	}
	

    // Delay
    virtual void addDelayTime(double delay_time_ms) {
		this->delay_time_ms += delay_time_ms;
	}

    virtual double getDelayTime() const {
		return this->delay_time_ms;
	}


    // Sorting
	virtual bool operator<(const PlayerPin& pin) const {
		if (_ticks != pin._ticks)
			return _ticks < pin._ticks;
		return priority < pin.priority;
	}

    // Playback
    virtual void pluckTooth() = 0;

};



#endif // PLAYER_PIN_HPP