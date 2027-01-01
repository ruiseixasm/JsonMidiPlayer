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


#include "JsonMidiPlayer.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

// Testing program in the project folder
//   Windows: .\build\Release\JsonMidiPlayer.exe -v .\windows_exported_lead_sheet_melody_jmp.json
//            .\build\Release\JsonMidiPlayer.exe -Version
//   Linux: ./build/Release/JsonMidiPlayer.out -v ./linux_exported_lead_sheet_melody_jmp.json
//          ./build/Release/JsonMidiPlayer.out -Version

// #ifdef _WIN32    // Check if it's a Windows machine
#ifdef _MSC_VER     // Check if using Microsoft compiler (Visual Studio 2019 or later) (#if _MSC_VER >= 1920)
    #include <third_party/getopt.h> // Used to process inputed arguments from the command line
#else
    #include <getopt.h>             // Used to process inputed arguments from the command line
#endif

void printUsage(const char *programName) {
    std::cout << "Usage: " << programName << " [options] input_file_1.json [input_file_2.json]\n"
              << "Options:\n"
              << "  -h, --help       Show this help message and exit\n"
              << "  -a, --all        Runs all tests exhaustively\n"
              << "  -V, --version    Prints the current version number\n\n"
              << "More info here: https://github.com/ruiseixasm/JsonMidiPlayer\n\n";
}



void assert_result(bool passed, int test_id, int& total_errors) {
    if (passed) {
        std::cout << ".";
    } else {
        std::cout << "|" << test_id << "|";
        ++total_errors;
    }
}


int test_json_message(int all) {

	int total_errors = 0;

	std::cout << "\tTesting JsonTalkie/JsonMessage.hpp: [";

	ConsolePrint console;


	JsonMessage json_message;
	assert_result(
		json_message.get_message_value() == MessageValue::TALKIE_MSG_NOISE,
		0, total_errors
	);
	

	assert_result(
		json_message.get_broadcast_value() == BroadcastValue::TALKIE_BC_NONE,
		1, total_errors
	);

	
	json_message.set_message_value(MessageValue::TALKIE_MSG_CALL);
	assert_result(
		json_message.get_message_value() == MessageValue::TALKIE_MSG_CALL,
		2, total_errors
	);


	json_message.set_broadcast_value(BroadcastValue::TALKIE_BC_REMOTE);
	assert_result(
		json_message.get_broadcast_value() == BroadcastValue::TALKIE_BC_REMOTE,
		3, total_errors
	);


	assert_result(
		json_message.get_message_value() == MessageValue::TALKIE_MSG_CALL,
		4, total_errors
	);


	// {"m":24,"f":"JMC","a":1,"0":0,"1":0,"2":100,"i":11625,"t":"mega","c":3103}	74 chars
	json_message.deserialize_buffer("{\"m\":24,\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":\"mega\",\"c\":3103}", 74);
	// json_message.write_to(console);
	assert_result(
		json_message._validate_checksum(),
		5, total_errors
	);


	json_message.deserialize_buffer("{\"m\":24,\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":\"mega\",\"c\":3103}", 74);
	json_message._try_to_reconstruct();
	// json_message.write_to(console);
	assert_result(
		json_message._validate_checksum(),
		6, total_errors
	);
	

	// {"m^:24,"f":"JMC","a":1,"0":0,"1":0,"2":100,"i":11625,"t":"mega","c":3103}	74 chars
	json_message.deserialize_buffer("{\"m^:24,\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":\"mega\",\"c\":3103}", 74);
	assert_result(
		!json_message._validate_checksum(),
		7, total_errors
	);


	json_message.deserialize_buffer("{\"m^:24,\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":\"mega\",#c\":3103}", 74);
	json_message._try_to_reconstruct();
	// json_message.write_to(console);
	assert_result(
		json_message._validate_checksum(),
		8, total_errors
	);


	json_message.deserialize_buffer("{\"m^:24,\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":=mega\",\"c\":3103}", 74);
	json_message._try_to_reconstruct();
	// json_message.write_to(console);
	assert_result(
		json_message._validate_checksum(),
		9, total_errors
	);


	json_message.deserialize_buffer("{\"m\":240\"f\":\"JMC\",\"a\":1,\"0\":0,\"1\":0,\"2\":100,\"i\":11625,\"t\":=mega\",\"c\":3103}", 74);
	json_message._try_to_reconstruct();
	// json_message.write_to(console);
	assert_result(
		json_message._validate_checksum(),
		10, total_errors
	);


	JsonMessage json_message_2(MessageValue::TALKIE_MSG_CALL, BroadcastValue::TALKIE_BC_REMOTE);
	assert_result(
		json_message_2.get_message_value() == MessageValue::TALKIE_MSG_CALL && json_message_2.get_broadcast_value() == BroadcastValue::TALKIE_BC_REMOTE,
		11, total_errors
	);

	
	JsonMessage json_message_copy(json_message_2);
	assert_result(
		json_message_copy.get_message_value() == MessageValue::TALKIE_MSG_CALL && json_message_copy.get_broadcast_value() == BroadcastValue::TALKIE_BC_REMOTE,
		12, total_errors
	);


	JsonMessage json_message_set = json_message_copy;
	assert_result(
		json_message_set.get_message_value() == MessageValue::TALKIE_MSG_CALL && json_message_set.get_broadcast_value() == BroadcastValue::TALKIE_BC_REMOTE,
		13, total_errors
	);


	assert_result(
		json_message_set == json_message_copy,
		14, total_errors
	);


	assert_result(
		json_message_set.set_message_value(MessageValue::TALKIE_MSG_TALK) && json_message_set.set_broadcast_value(BroadcastValue::TALKIE_BC_LOCAL),
		15, total_errors
	);


	assert_result(
		json_message_set != json_message_copy,
		16, total_errors
	);


	BroadcastValue broadcast_value = BroadcastValue::TALKIE_BC_REMOTE;
	JsonMessage json_message_empty;

	assert_result(
		!json_message_empty._try_read_broadcast_value(&broadcast_value) && broadcast_value == BroadcastValue::TALKIE_BC_REMOTE,
		17, total_errors
	);


	assert_result(
		json_message_set._try_read_broadcast_value(&broadcast_value) && broadcast_value == BroadcastValue::TALKIE_BC_LOCAL,
		18, total_errors
	);


	JsonMessage json_message_without_broadcast_set;
	json_message_without_broadcast_set.set_message_value(MessageValue::TALKIE_MSG_LIST);
	// json_message_without_broadcast_set.write_to(console);

	assert_result(
		json_message_without_broadcast_set.get_message_value() == MessageValue::TALKIE_MSG_LIST 
		&& json_message_without_broadcast_set.get_broadcast_value() == BroadcastValue::TALKIE_BC_NONE,
		19, total_errors
	);



	std::cout << "]" << std::endl;

	return total_errors;
}


int main(int argc, char *argv[]) {

	int total_errors = 0;
	int all = 0;
    int option_index = 0;

    struct option long_options[] = {
        {"help",    no_argument,       nullptr, 'h'},
        {"all", 	no_argument,       nullptr, 'a'},
        {"version", no_argument,       nullptr, 'V'},
        {nullptr,   0,                 nullptr,  0 }
    };

    while (true) {
        int c = getopt_long(argc, argv, "hl:b:rf:vV", long_options, &option_index);
        if (c == -1) break;

        switch (c) {
            case 'h':
                printUsage(argv[0]);
                return 0;   // avoids the execution of any file
            case 'a':
                all = 1;
                break;
            case 'V': // Handle the --version option
                std::cout << "JsonMidiPlayer " << VERSION << std::endl;
                return 0;   // Exit after printing the version
            case '?':
				std::cerr << "[ERROR] Unknown option" << std::endl;
				return 53;
            default:
                break;	// Can be run without any paramenter
        }
    }


	std::cout << "Running JsonMidiPlayer tests..." << std::endl;

    // Add tests here.

	total_errors += test_json_message(all);

    std::cout << "Tests completed with a total of " << total_errors << " errors!" << std::endl;


    return total_errors;
}
