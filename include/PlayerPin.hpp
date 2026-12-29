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


class PlayerPin {


public:
    virtual ~PlayerPin() = default;

    // Position
    virtual void setTime_ms(double time_milliseconds) = 0;
    virtual double getTime_ms() const = 0;

    // Playback
    virtual void pluckTooth() = 0;

    // Delay
    virtual void addDelayTime(double delay_time_ms) = 0;
    virtual double getDelayTime() const = 0;

    // Priority
    virtual unsigned char getPriority() const = 0;

    // Sorting
    virtual bool operator<(const PlayerPin& pin) const = 0;

};



#endif // PLAYER_PIN_HPP