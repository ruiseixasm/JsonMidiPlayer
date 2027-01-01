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


// Include order, useful convention:
// 	1. The corresponding header (in .cpp files), if applicable.
// 	2. Your own project headers.
// 	3. Third-party library headers.
// 	4. Standard library headers.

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
              << "  -l, --loops      The amount of loops the playlist will be played with 1 loop as the default\n"
              << "  -b, --bpm        Sets a global Tempo to be used instead the one in the playlist file\n"
              << "  -r, --record     Plays with the transport control in record mode\n"
              << "  -f, --from       Sets the from name when sending JsonTalkie messages\n"
              << "  -F, --fps        Sets the frames per second of the Midi Time Code (MTC) messages (default is 30)\n"
              << "  -v, --verbose    Enable verbose mode\n"
              << "  -V, --version    Prints the current version number\n\n"
              << "More info here: https://github.com/ruiseixasm/JsonMidiPlayer\n\n";
}

int main(int argc, char *argv[]) {

	int loops = 1;
	int bpm = 0;
	int record = 0;
	std::string from = "";
	int mtc_fps = 30;
    int verbose = 0;
    int option_index = 0;

    struct option long_options[] = {
        {"help",    no_argument,       nullptr, 'h'},
    	{"loops",   required_argument, nullptr, 'l'},
    	{"bpm",   	required_argument, nullptr, 'b'},
        {"record", 	no_argument,       nullptr, 'r'},
    	{"from",   	required_argument, nullptr, 'f'},
        {"fps", 	required_argument, nullptr, 'F'},
        {"verbose", no_argument,       nullptr, 'v'},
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
            case 'l': {
                char* end = nullptr;
                errno = 0;
                long n = std::strtol(optarg, &end, 10);
                if (errno != 0 || end == optarg || *end != '\0' || n < 0) {
                    std::cerr << "[ERROR] Invalid amount of loops: " << optarg << std::endl;
                    return 50;
                }
                loops = static_cast<int>(n);
                break;
            }
            case 'b': {
                char* end = nullptr;
                errno = 0;
                long n = std::strtol(optarg, &end, 10);
                if (errno != 0 || end == optarg || *end != '\0' || n <= 0) {
                    std::cerr << "[ERROR] Invalid bpm value: " << optarg << std::endl;
                    return 51;
                }
                bpm = static_cast<int>(n);
                break;
            }
            case 'r':
                record = 1;
                break;
            case 'f':
				if (optarg != nullptr) {
					from = optarg;
				}
                break;
            case 'F': {
                char* end = nullptr;
                errno = 0;
                long n = std::strtol(optarg, &end, 10);
                if (errno != 0 || end == optarg || *end != '\0' || n <= 0) {
                    std::cerr << "[ERROR] Invalid amount of fps: " << optarg << std::endl;
                    return 52;
                }
                mtc_fps = static_cast<int>(n);
                break;
            }
            case 'v':
                verbose = 1;
                break;
            case 'V': // Handle the --version option
                std::cout << "JsonMidiPlayer " << VERSION << std::endl;
                return 0;   // Exit after printing the version
            case '?':
				std::cerr << "[ERROR] Unknown option" << std::endl;
				return 53;
            default:
                abort();
        }
    }

    if (argc < optind + 1) {    // optind points to the first non-option argument (at least 1 file)
        std::cerr << "[ERROR] Missing input file(s)\n";
        printUsage(argv[0]);
        return 54;
    }

    int read_files = 0;
    std::stringstream json_files_buffer;
    json_files_buffer << "[";
    for (size_t filename_position = optind; filename_position < argc; filename_position++) {

        const char* filename = argv[filename_position];
        std::ifstream json_file(filename);
        if (!json_file.is_open()) {
            std::cerr << "[FAIL] Could not open the file: " << filename << std::endl;
            continue;
        }
        read_files++;
        json_files_buffer << json_file.rdbuf() << ",";
        json_file.close();
    }
    if (read_files == 0) {
        std::cerr << "[ERROR] No files read" << std::endl;
        return 55;
	}
    
    std::string json_files_list = json_files_buffer.str();
    // Replace last "," with a "]"
    json_files_list.back() = ']';

    return play(json_files_list.c_str(), loops, bpm, record, from, mtc_fps, verbose);
}
