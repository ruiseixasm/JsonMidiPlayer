/*
JsonTalkie - Json Talkie is intended for direct IoT communication.
Original Copyright (c) 2025 Rui Seixas Monteiro. All right reserved.
This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.
This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Lesser General Public License for more details.
https://github.com/ruiseixasm/JsonTalkie
*/


/**
 * @file JsonTalker.h
 * @brief JSON message handler for Talkie communication protocol.
 *        This class acts on the received JsonMessage accordingly
 *        to its manifesto.
 * 
 * This class provides efficient, memory-safe JSON message manipulation 
 * for embedded systems with constrained resources. It implements a 
 * schema-driven JSON protocol optimized for Arduino environments.
 * 
 * @warning This class uses messages of the type JsonMessage.
 * 
 * @author Rui Seixas Monteiro
 * @date Created: 2026-01-15
 * @version 2.1.0
 */

#ifndef JSON_TALKER_H
#define JSON_TALKER_H

// #include <Arduino.h>        // Needed for Serial given that Arduino IDE only includes Serial in .ino files!
#include "BroadcastSocket.h"


// #define JSON_TALKER_DEBUG
// #define JSON_TALKER_DEBUG_NEW
// #define JSON_TALKER_DEBUG_CHECKSUM


using LinkType			= TalkieCodes::LinkType;
using TalkerMatch 		= TalkieCodes::TalkerMatch;
using BroadcastValue 	= TalkieCodes::BroadcastValue;
using MessageValue 		= TalkieCodes::MessageValue;
using SystemValue 		= TalkieCodes::SystemValue;
using MuteValue 		= TalkieCodes::MuteValue;
using RogerValue 		= TalkieCodes::RogerValue;
using ErrorValue 		= TalkieCodes::ErrorValue;
using ValueType 		= TalkieCodes::ValueType;


class TalkerManifesto;
class MessageRepeater;


/**
 * @class JsonTalker
 * @brief Represents a Talker, the Talker is the class that processes and generates
 *        json messages based on its associated `Manifesto` and its linked place
 * 
 * A Talker handles transmissions based on its name and channel, a channel of `255`
 * means a disabled channel, resulting in no response to any channel.
 * 
 * @note This class is the antitheses of the `BroadcastSocket` class in the sense that
 *       it works with the Repeater in between and as response.
 */
class JsonTalker {
public:
	
	struct TraceMessage {
		uint16_t identity;
		MessageValue message_value;
		bool active = false;
	};

	/**
	 * @brief Represents an Action with a name and a description
	 * 
	 * An Action placed in a list has it's position matched with is
	 * callable index number.
	 */
    struct Action {
        const char* name;
        const char* desc;
    };

	
private:
    
	struct RecoveryMessage {
		uint16_t transmitted_time;
		JsonMessage message;
		bool active = false;
	};

	MessageRepeater* _message_repeater = nullptr;
	LinkType _link_type = LinkType::TALKIE_LT_NONE;

    const char* _name;      // Name of the Talker
    const char* _desc;      // Description of the Device
	TalkerManifesto* _manifesto = nullptr;
    uint8_t _channel = 255;	// Channel 255 means NO channel response
    MuteValue _mute_value = MuteValue::TALKIE_MV_NONE;
	TraceMessage _trace_message;
	RecoveryMessage _recovery_message;

	uint16_t _count_rogers = 0;
	uint16_t _count_negatives = 0;
	uint16_t _count_says_again = 0;

    enum CallCount : uint8_t {
        TALKIE_CC_ROGERS,
        TALKIE_CC_NEGATIVES,
        TALKIE_CC_SAYS_AGAIN,
    };


    /**
     * @brief Increments the totals of calls accordingly to it's result
     * @param call_count What is to be incremented
     */
	void _increment_call_count(CallCount call_count) {
		switch (call_count) {

			case TALKIE_CC_ROGERS:
			{
				if (_count_rogers < 0xFFFF) {
					_count_rogers++;
					return;
				}
			}
			break;
			
			case TALKIE_CC_NEGATIVES:
			{
				if (_count_negatives < 0xFFFF) {
					_count_negatives++;
					return;
				}
			}
			break;
			
			case TALKIE_CC_SAYS_AGAIN:
			{
				if (_count_says_again < 0xFFFF) {
					_count_says_again++;
					return;
				}
			}
			break;
			
		}
		// reset due to overflow
		_count_rogers = 0;
		_count_negatives = 0;
		_count_says_again = 0;
	}


	/**
     * @brief Returns the description of the board where the Talker is being run on
     */
	static const char* _board_description() {
		
		// The Board description string shouldn't be greater than 38 chars
		// {"m":7,"f":"","s":2,"b":1,"t":"","i":60019,"0":"","c":13557} <-- 128 - (60 + 2*15) = 38

		#ifdef __AVR__
			#if (RAMEND - RAMSTART + 1) == 2048
				return "Arduino Uno/Nano (ATmega328P)";
			#elif (RAMEND - RAMSTART + 1) == 8192
				return "Arduino Mega (ATmega2560)";
			#else
				return "Unknown AVR Board";
			#endif
			
		#elif defined(ESP8266)
			static char buffer[50];
			snprintf(buffer, sizeof(buffer), "ESP8266 (ID %u)", ESP.getChipId());
			return buffer;
			
		// Typical description 'ESP32 (Rev 100) (ID 00002C088DBF714A)' <-- 37 chars
		#elif defined(ESP32)
			static char buffer[TALKIE_MAX_LEN];
    		uint64_t chipId = ESP.getEfuseMac();
			snprintf(buffer, sizeof(buffer),
				"ESP32 (Rev %d) (ID %08lX%08lX)",
             	ESP.getChipRevision(),
				(uint32_t)(chipId >> 32),  // Upper 32 bits
				(uint32_t)chipId);         // Lower 32 bits
			return buffer;
			
		#elif defined(TEENSYDUINO)
			#if defined(__IMXRT1062__)
				return "Teensy 4.0/4.1 (i.MX RT1062)";
			#elif defined(__MK66FX1M0__)
				return "Teensy 3.6 (MK66FX1M0)";
			#elif defined(__MK64FX512__)
				return "Teensy 3.5 (MK64FX512)";
			#elif defined(__MK20DX256__)
				return "Teensy 3.2/3.1 (MK20DX256)";
			#elif defined(__MKL26Z64__)
				return "Teensy LC (MKL26Z64)";
			#else
				return "Unknown Teensy Board";
			#endif

		#elif defined(__arm__)
			return "ARM-based Board";

		#else
			return "Unknown Board";

		#endif
	}


	/**
     * @brief Verifies and sets the message fields before its following transmission
     * @param json_message The json message being prepared to be sent
     */
	bool _prepareMessage(JsonMessage& json_message) {

		// It's a Recovery message, already prepared
		if (&json_message == &_recovery_message.message) return true;	// It's a resend

		MessageValue message_value = json_message.get_message_value();
		if (message_value < MessageValue::TALKIE_MSG_ECHO) {	// Self Talker generated

			#ifdef JSON_TALKER_DEBUG
			Serial.print(F("\t\t\t\t_prepareMessage1.3: Setting a new identifier (i) for :"));
			json_message.write_to(Serial);
			Serial.println();  // optional: just to add a newline after the JSON
			#endif

			uint16_t identity = (uint16_t)millis();
			if (!(json_message.set_from_name(_name) && json_message.set_identity(identity))) {
				return false;	// Makes sure it can set MUST have fields
			}
			_trace_message.identity = identity;	// Faster this way
			_trace_message.message_value = json_message.get_message_value();
			_trace_message.active = true;

		} else {	// errors and echoes responses, NOT Self Talker generated
			
			if (_mute_value == MuteValue::TALKIE_MV_ALL) return false;	// All muted, returns no echo or error

			if (json_message.is_to_name(_name)) {
				
				#ifdef JSON_TALKER_DEBUG
				Serial.print(F("\t\t\t\t_prepareMessage1.1: IS TO NAME:"));
				json_message.write_to(Serial);
				Serial.println();  // optional: just to add a newline after the JSON
				#endif

				json_message.swap_to_with_from();
				
				#ifdef JSON_TALKER_DEBUG
				Serial.print(F("\t\t\t\t_prepareMessage1.1: SWAPPED MESSAGE:"));
				json_message.write_to(Serial);
				Serial.println();  // optional: just to add a newline after the JSON
				#endif

			} else if (!json_message.is_from_name(_name)) {
				json_message.swap_from_with_to();
				if (!json_message.set_from_name(_name)) return false;	// Unable to set FROM (must have)
			}

			#ifdef JSON_TALKER_DEBUG
			Serial.print(F("\t\t\t\t_prepareMessage1.4: Keeping the same identifier (i): "));
			json_message.write_to(Serial);
			Serial.println();  // optional: just to add a newline after the JSON
			#endif

			// No replies DOESN'T apply to errors, just echoes
			return !(json_message.is_no_reply() && message_value == MessageValue::TALKIE_MSG_ECHO);
		}
		return true;
	}


	/** @brief Gets the total number of sockets regardless the link type */
	uint8_t _socketsCount();


	/**
     * @brief Gets the socket pointer given by the socket index
     * @param socket_index The index of the socket to get
     * @return Returns the BroadcastSocket pointer or nullptr if none
     */
	BroadcastSocket* _getSocket(uint8_t socket_index);


	/** @brief Returns the class name of the manifesto */
	const char* _manifesto_name() const;


	/** @brief Returns the number of actions in the manifesto */
	uint8_t _actionsCount() const;

	
	/** @brief Returns the actions array */
	const Action* _getActionsArray() const;


	/**
     * @brief Returns the index Action for a given Action name
     * @param name The name of the Action
     * @return The index number of the action or 255 if none was found
     */
	uint8_t _actionIndex(const char* name) const;


	/**
     * @brief Confirms the index Action for a given index Action
     * @param index The index of the Action to be confirmed
     * @return The index number of the action or 255 if none exists
     */
	uint8_t _actionIndex(uint8_t index) const;

		
    /**
     * @brief Calls a given Action by it's index number
     * @param index The index of the Action being called
     * @param json_message The json message made available for manipulation
     * @param talker_match The type of matching concerning the Talker call
     * @return Returns true if the call if successful (roger) or false if not (negative)
     */
	bool _actionByIndex(uint8_t index, JsonMessage& json_message, TalkerMatch talker_match);


    /**
     * @brief The method that processes the received echoes of the messages sent
     * @param json_message The json message made available for manipulation
     * @param talker_match The type of matching concerning the Talker call
	 * 
	 * This method is intended to process the echoes from the talker sent messages.
     */
	void _echo(JsonMessage& json_message, MessageValue message_value, TalkerMatch talker_match);


    /**
     * @brief The method that processes the received errors of the messages sent
     * @param json_message The json message made available for manipulation
     * @param talker_match The type of matching concerning the Talker call
	 * 
	 * This method is intended to process the errors from the talker sent messages.
     */
	void _error(JsonMessage& json_message, ErrorValue error_value, TalkerMatch talker_match);


    /**
     * @brief The method that processes the noisy messages received
     * @param json_message The json message made available for manipulation
     * @param talker_match The type of matching concerning the Talker call
	 * 
     * @note This method excludes noisy messages associated to errors (with error field).
     */
	void _noise(JsonMessage& json_message, TalkerMatch talker_match);


public:

    // Explicitly disabled the default constructor
    JsonTalker() = delete;
        
    JsonTalker(const char* name, const char* desc, TalkerManifesto* manifesto = nullptr, uint8_t channel = 255)
        : _name(name), _desc(desc), _manifesto(manifesto), _channel(channel) {}


	/**
     * @brief Method intended to be called by the Repeater class by its public loop method
	 * 
     * @note This method being underscored means to be called internally only.
     */
    void _loop();


    // ============================================
    // GETTERS - FIELD VALUES
    // ============================================
	
    /**
	 * @brief Get the name of the Talker
     * @return A pointer to the Talker name string
     */
	const char* get_name() const { return _name; }
	
	
    /**
	 * @brief Get the description of the Talker
	 * @return A pointer to the Talker description string
     */
	const char* get_desc() const { return _desc; }

	
    /**
     * @brief Get the channel of the Talker
     * @return The channel number of the Talker
     */
	uint8_t get_channel() const { return _channel; }
	
	
    /**
     * @brief Get the mute value of the Talker
     * @return Returns the mute value, NONE, CALLS or ALL
     */
	MuteValue get_muted() const { return _mute_value; }


    /**
     * @brief Get the Link Type with the Message Repeater
     * @return Returns the Link Type (ex. DOWN_LINKED)
     */
	LinkType getLinkType() const { return _link_type; }


	/**
     * @brief Gets the Repeater pointer enabling its direct access
	 * 
     * @return Returns the MessageRepeater pointer of the Talker
     */
	const MessageRepeater* getMessageRepeater() const {
		return _message_repeater;
	}


    /**
     * @brief Get the last transmitted non echo message
     * @return Returns `TraceMessage` with the message id and value
     * 
     * @note This is used to pair the message id with its echo
     */
    const TraceMessage& getTraceMessage() const { return _trace_message; }


    // ============================================
    // SETTERS - FIELD MODIFICATION
    // ============================================

    /**
     * @brief Set channel number
     * @param channel Channel number for which the Talker will respond
     */
    void set_channel(uint8_t channel) { _channel = channel; }


    /**
     * @brief Intended to be used by the Message Repeater only
     * @param message_repeater The Message Repeater pointer
     * @param link_type The Link Type with the Message Repeater
     * 
     * @note This method is used by the Message Repeater to set up the Talker
     */
	void _setLink(MessageRepeater* message_repeater, LinkType link_type);


    /**
     * @brief Set the Talker mute value (level of muting)
     * @param mute_value The mute level concering the echoes and error
     */
    void set_mute(MuteValue mute_value) { _mute_value = mute_value; }

	
    /**
     * @brief Transmits the message directly to the Repeater as talker
     * @param json_message The json message to be processed by the talker
     * @return true if successfully sent via Socket
     * 
     * @note This method sends directly to the Repeater as talker
     */
	bool transmitToRepeater(JsonMessage& json_message);
	

    /**
     * @brief Message handler of the talker, or, the talker input
     * @param json_message The json message to be processed by the talker
     * @param talker_match The type of matching to be considered (ANY is the default match)
     * 
     * @note This method bypasses the Repeater by allowing direct access to the talker
     */
    void handleTransmission(JsonMessage& json_message, TalkerMatch talker_match = TalkerMatch::TALKIE_MATCH_ANY) {

		MessageValue message_value = json_message.get_message_value();

		#ifdef JSON_TALKER_DEBUG_NEW
		Serial.print(F("\t\thandleTransmission1: "));
		json_message.write_to(Serial);
		Serial.print(" | ");
		Serial.println(static_cast<int>( message_value ));
		#endif

		switch (message_value) {

			case MessageValue::TALKIE_MSG_CALL:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				{
					if (_manifesto) {
						uint8_t index_found_i = json_message.get_action_index();	// returns 255 if not found

						if (index_found_i < 255) {
							index_found_i = _actionIndex(index_found_i);
						} else {
							char action_name[TALKIE_NAME_LEN];
							if (json_message.get_action_name(action_name, TALKIE_NAME_LEN)) {
								index_found_i = _actionIndex(action_name);
							}
						}
						if (index_found_i < 255) {

							#ifdef JSON_TALKER_DEBUG
							Serial.print(F("\tRUN found at "));
							Serial.print(index_found_i);
							Serial.println(F(", now being processed..."));
							#endif

							// ROGER should be implicit for CALL to spare json string size for more data index value nth
							if (!_actionByIndex(index_found_i, json_message, talker_match)) {
								_increment_call_count(TALKIE_CC_NEGATIVES);
								json_message.set_roger_value(RogerValue::TALKIE_RGR_NEGATIVE);
							} else {
								_increment_call_count(TALKIE_CC_ROGERS);
							}
						} else {
							_increment_call_count(TALKIE_CC_SAYS_AGAIN);
							json_message.set_roger_value(RogerValue::TALKIE_RGR_SAY_AGAIN);
						}
					} else {
						json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
					}
					// In the end sends back the processed message (single message, one-to-one)
					if (_mute_value == MuteValue::TALKIE_MV_NONE) transmitToRepeater(json_message);
				}
				break;
			
			case MessageValue::TALKIE_MSG_TALK:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				json_message.set_nth_value_string(0, _desc, TALKIE_MAX_LEN);
				// In the end sends back the processed message (single message, one-to-one)
				transmitToRepeater(json_message);
				break;
			
			case MessageValue::TALKIE_MSG_CHANNEL:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				if (!json_message.get_nth_value_number(0, &_channel)) {

					json_message.set_nth_value_number(0, _channel);
				}
				// In the end sends back the processed message (single message, one-to-one)
				transmitToRepeater(json_message);
				break;
			
			case MessageValue::TALKIE_MSG_PING:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				// Talker name already set in FROM (ready to transmit)
				transmitToRepeater(json_message);
				break;
			
			case MessageValue::TALKIE_MSG_LIST:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				if (_manifesto) {
					
					const Action* actions = _getActionsArray();
					if (json_message.has_action()) {
						uint8_t index_found_i = json_message.get_action_index();	// returns 255 if not found

						if (index_found_i < 255) {
							index_found_i = _actionIndex(index_found_i);
						} else {
							char action_name[TALKIE_NAME_LEN];
							if (json_message.get_action_name(action_name, TALKIE_NAME_LEN)) {
								index_found_i = _actionIndex(action_name);
							}
						}
						json_message.remove_action();
						if (index_found_i < 255) {
							json_message.set_nth_value_number(0, index_found_i);
							json_message.set_nth_value_string(1, actions[index_found_i].name, TALKIE_NAME_LEN);
							json_message.set_nth_value_string(2, actions[index_found_i].desc, TALKIE_MAX_LEN);
						} else {
							json_message.set_roger_value(RogerValue::TALKIE_RGR_SAY_AGAIN);
						}
						transmitToRepeater(json_message);	// One-to-One
					} else {
						uint8_t total_actions = _actionsCount();	// This makes the access safe
						for (uint8_t action_i = 0; action_i < total_actions; ++action_i) {
							
							json_message.set_nth_value_number(0, action_i);
							json_message.set_nth_value_string(1, actions[action_i].name, TALKIE_NAME_LEN);
							json_message.set_nth_value_string(2, actions[action_i].desc, TALKIE_MAX_LEN);
							transmitToRepeater(json_message);	// Many-to-One
							json_message.remove_all_nth_values();	// Makes sure there is space for each new action
						}
						if (!total_actions) {
							json_message.set_roger_value(RogerValue::TALKIE_RGR_NIL);
							transmitToRepeater(json_message);	// One-to-One
						}
					}
				} else {
					json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
					transmitToRepeater(json_message);		// One-to-One
				}
				break;
			
			case MessageValue::TALKIE_MSG_SYSTEM:
				json_message.set_message_value(MessageValue::TALKIE_MSG_ECHO);
				if (json_message.has_system()) {

					SystemValue system_value = json_message.get_system_value();

					switch (system_value) {

						case SystemValue::TALKIE_SYS_MANIFESTO:
							if (_manifesto) {
								json_message.set_nth_value_string(0, _manifesto_name());
								json_message.set_nth_value_number(1, (uint32_t)getLinkType());
							} else {
								json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
							}
							break;

						case SystemValue::TALKIE_SYS_BOARD:
							json_message.set_nth_value_string(0, _board_description());
							break;

						case SystemValue::TALKIE_SYS_SOCKETS:
							{
								uint8_t sockets_count = _socketsCount();
								for (uint8_t socket_i = 0; socket_i < sockets_count; ++socket_i) {
									const BroadcastSocket* socket = _getSocket(socket_i);	// Safe sockets_count already
									json_message.set_nth_value_number(0, socket_i);
									json_message.set_nth_value_string(1, socket->class_description());
									uint32_t link_pair = (uint32_t)socket->getLinkType() * 10 + (uint32_t)socket->isBridged();
									json_message.set_nth_value_number(2, link_pair);
									transmitToRepeater(json_message);	// Many-to-One
								}
								if (!sockets_count) {
									json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
								} else {
									return;	// All transmissions already done by the if condition above
								}
							}
							break;

						case SystemValue::TALKIE_SYS_MUTE:
							{
								uint8_t mute_value_level = 0;
								if (json_message.get_nth_value_number(0, &mute_value_level)) {
									_mute_value = (MuteValue)mute_value_level;
								} else {
									json_message.set_nth_value_number(0, (uint32_t)_mute_value);
								}
							}
							break;

						case SystemValue::TALKIE_SYS_DELAY:
							{
								uint8_t socket_index;
								if (json_message.get_nth_value_number(0, &socket_index)) {
									BroadcastSocket* socket = _getSocket(socket_index);
									if (socket) {
										uint8_t max_delay_ms;
										if (json_message.get_nth_value_number(1, &max_delay_ms)) {
											socket->set_max_delay(max_delay_ms);
										} else {
											json_message.set_nth_value_number(1, socket->get_max_delay());
										}
									} else {
										json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
									}
								} else {
									uint8_t sockets_count = _socketsCount();
									for (uint8_t socket_i = 0; socket_i < sockets_count; ++socket_i) {
										const BroadcastSocket* socket = _getSocket(socket_i);	// Safe sockets_count already
										json_message.set_nth_value_number(0, socket_i);
										json_message.set_nth_value_number(1, socket->get_max_delay());
										transmitToRepeater(json_message);	// Many-to-One
									}
									if (!sockets_count) {
										json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
									} else {
										return;	// All transmissions already done by the if condition above
									}
								}
							}
							break;

						case SystemValue::TALKIE_SYS_ERRORS:
							{
								uint8_t sockets_count = _socketsCount();
								for (uint8_t socket_i = 0; socket_i < sockets_count; ++socket_i) {
									
									json_message.set_nth_value_number(0, socket_i);
									const BroadcastSocket* socket = _getSocket(socket_i);	// Safe sockets_count already
									// {"m":7,"s":6,"b":1,"i":12345,"f":"","t":"","0":255,"1":12345,"2":12345,"3":12345,"4":12345,"c":12345} <-- 128 - (101 + 2*10) = 7 (>= 0 OK!)
									json_message.set_nth_value_number(1, socket->get_lost_count());
									json_message.set_nth_value_number(2, socket->get_recoveries_count());
									json_message.set_nth_value_number(3, socket->get_drops_count());
									json_message.set_nth_value_number(4, socket->get_fails_count());
					
									transmitToRepeater(json_message);	// Many-to-One
								}
								if (!sockets_count) {
									json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
								} else {
									return;	// All transmissions already done by the if condition above
								}
							}
							break;

						case SystemValue::TALKIE_SYS_CALLS:
							{
								if (_manifesto) {

									if (json_message.has_nth_value_number(0)) {
										_count_rogers = 0;
										_count_negatives = 0;
										_count_says_again = 0;
									}

									const uint32_t total_calls =
										(uint32_t)_count_rogers + (uint32_t)_count_negatives + (uint32_t)_count_says_again;

									json_message.set_nth_value_number(0, total_calls);
									json_message.set_nth_value_number(1, _count_rogers);
									json_message.set_nth_value_number(2, _count_negatives);
									json_message.set_nth_value_number(3, _count_says_again);

								} else {
									json_message.set_roger_value(RogerValue::TALKIE_RGR_NO_JOY);
								}
							}
							break;

						default: break;
					}

					// In the end sends back the processed message (single message, one-to-one)
					transmitToRepeater(json_message);
				}
				break;
			
			case MessageValue::TALKIE_MSG_ECHO:
				if (_manifesto && talker_match == TalkerMatch::TALKIE_MATCH_BY_NAME) {	// It's for me

					// Makes sure it has the same id first (echo match condition)
					uint16_t echo_message_id = json_message.get_identity();

					#ifdef JSON_TALKER_DEBUG_NEW
					Serial.print(F("\t\thandleTransmission2 (ECHO): "));
					json_message.write_to(Serial);
					Serial.print(" | ");
					Serial.print(echo_message_id);
					Serial.print(" | ");
					Serial.print(_trace_message.identity);
					Serial.print(" | ");
					Serial.println(_name);
					#endif

					if (echo_message_id == _trace_message.identity) {
						_echo(json_message, _trace_message.message_value, talker_match);
					}
				}
				break;
			
			case MessageValue::TALKIE_MSG_ERROR:
				{					
					#ifdef JSON_TALKER_DEBUG_CHECKSUM
					Serial.print(F("\t\t\thandleTransmission2.1 (ERROR): "));
					json_message.write_to(Serial);
					Serial.print(" | ");
					Serial.print(json_message.get_identity());
					Serial.print(" | ");
					Serial.print(_recovery_message.transmitted_time);
					Serial.print(" | ");
					Serial.println(_recovery_message.active);
					#endif

					ErrorValue error_value = json_message.get_error_value();
					switch (error_value) {

						case ErrorValue::TALKIE_ERR_CHECKSUM:
						
							if (_recovery_message.active) {

								if (_recovery_message.message.has_key('M')) {	// Allows 2 retries
									_recovery_message.active = false;
								} else {
									// This becomes equivalent to NOISE, given that 'M' isn't a recognizable message value and NOISE is the default value
									_recovery_message.message.replace_key('m', 'M');	// Tags it as a Recovery message ('M')
								}

								#ifdef JSON_TALKER_DEBUG_CHECKSUM
								Serial.print(F("\t\t\thandleTransmission2.2 (ERROR): "));
								_recovery_message.message.write_to(Serial);
								Serial.print(" | ");
								Serial.print(json_message.get_identity());
								Serial.print(" | ");
								Serial.print(_recovery_message.transmitted_time);
								Serial.print(" | ");
								Serial.println(_recovery_message.active);
								#endif

								// Retransmits as is, and because it represents the same id as _recovery_message
								transmitToRepeater(_recovery_message.message);
							}
							break;
						
						default: break;
					}
					// Always send error messages to the User Manifesto
					_error(json_message, error_value, talker_match);
				}
				break;
			
			case MessageValue::TALKIE_MSG_NOISE:
				_noise(json_message, talker_match);
				break;
			
			default: break;
		}
    }

};


#endif // JSON_TALKER_H
