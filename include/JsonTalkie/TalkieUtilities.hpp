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

#ifndef TALKIE_UTILITIES_HPP
#define TALKIE_UTILITIES_HPP

#include <chrono>
#include <cstdint>
#include <charconv>
#include <string>
#include <system_error>


/**
 * @brief Returns the number of milliseconds elapsed since the program started.
 *
 * Emulates the Arduino `millis()` function using the C++ steady clock.
 *
 * @return A 32-bit unsigned millisecond counter (0-4,294,967,295).
 *
 * @note The counter wraps around approximately every 49.7 days.
 * @note Uses `std::chrono::steady_clock` to ensure monotonic time measurement.
 */
inline uint32_t millis() {
	
	// inline: It allows you to define the same function in multiple translation units, provided the definitions are identical.

	static const auto start = std::chrono::steady_clock::now();

	return static_cast<uint32_t>(
		std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - start
		).count()
	);
}



/**
 * @brief Sets an integer from a string.
 * @param value String containing the integer.
 * @param number Variable to receive the converted integer.
 * @return True if the entire string represents a valid integer; otherwise false.
 */
template <typename T>
bool setNumber(const std::string& value, T& number) {

	// Function templates have special ODR rules that allow their identical definitions to appear in multiple translation units.

    T result{};

    const auto [end, error] = std::from_chars(
        value.data(),
        value.data() + value.size(),
        result
    );

    if (error != std::errc{} || end != value.data() + value.size())
        return false;

    number = result;

    return true;
}



/**
 * @brief Abstract interface for writing byte sequences.
 *
 * Provides a lightweight, Arduino-compatible `Print` interface for
 * writing binary data to an output destination.
 *
 * @note Derived classes must implement the `write()` method.
 * @note The interface does not manage the output destination's lifetime.
 */
class Print {
public:

    /**
     * @brief Virtual destructor.
     *
     * Ensures proper destruction of derived classes through a base-class pointer.
     */
    virtual ~Print() = default;

    /**
     * @brief Writes a sequence of bytes to the output destination.
     *
     * @param buffer Pointer to the byte sequence to write.
     * @param size Number of bytes to write.
     *
     * @return Number of bytes successfully written.
     *
     * @note Returns the number of bytes actually written, which may be
     *       smaller than the requested size.
     */
    virtual size_t write(const uint8_t* buffer, size_t size) = 0;
};



/**
 * @brief Print implementation that writes bytes to the standard output.
 *
 * Implements the `Print` interface using `std::cout`.
 */
class ConsolePrint : public Print {
public:

    /**
     * @brief Writes a sequence of bytes to the standard output.
     *
     * @param buffer Pointer to the byte sequence to write.
     * @param size Number of bytes to write.
     *
     * @return Number of bytes written, or 0 if the output stream fails.
     */
    size_t write(const uint8_t* buffer, size_t size) override {
        std::cout.write(reinterpret_cast<const char*>(buffer), size);

        return std::cout ? size : 0;
    }
};



/**
 * @brief Returns the number of microseconds elapsed since the program started.
 *
 * Emulates the Arduino `micros()` function using the C++ steady clock.
 *
 * @return A 32-bit unsigned microsecond counter (0-4,294,967,295).
 *
 * @note The counter wraps around approximately every 71.6 minutes.
 * @note Uses `std::chrono::steady_clock` to ensure monotonic time measurement.
 */
inline uint32_t micros() {

    // inline: Allows identical function definitions in multiple translation units.

    static const auto start = std::chrono::steady_clock::now();

    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - start
        ).count()
    );
}


#endif // TALKIE_UTILITIES_HPP