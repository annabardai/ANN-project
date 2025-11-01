#include "SIFTData.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <cmath>
using namespace std;

void SIFTData::initialize_vectors() {
    vectors.resize(no_of_vectors);
}

void SIFTData::add_coordinate(int j, float coordinate) {
    vectors[j].push_back(coordinate);
}

SIFTData siftread(const std::string& filePath) {
    SIFTData sift;
    std::ifstream input(filePath, std::ios::binary);

    // Check if file exists
    if (!input) {
        std::cout << "Unable to open file" << std::endl;
        return SIFTData();
    }

    /*
        Each SIFT vector in .fvecs format:
        4 bytes : dimension (int32)  -> always 128 for SIFT
        128 * 4 bytes: float32 data  -> 128 coordinates
        Total = 516 bytes per vector
    */

    // Count how many vectors exist in the file
    input.seekg(0, ios::end);
    long file_size = input.tellg();
    input.seekg(0, ios::beg);
    sift.no_of_vectors = file_size / 516;

    // Variables for reading
    char byte;
    int offset = 0;                  // counts bytes
    int i = 0;                       // counts values inside a vector (0 = dimension, 1–128 = floats)
    int j = 0;                       // which vector we are filling
    unsigned char buffer[4];         // stores 4 bytes at a time
    bool initialized_vectors = false;

    while (input.get(byte)) {
        offset++;

        // Store byte in buffer
        buffer[(offset - 1) % 4] = (unsigned char)byte;

        // Every 4 bytes -> we can form one number
        if (offset % 4 == 0) {
            //little endian
            int int_value = (buffer[0]) |
                             (buffer[1] << 8) |
                             (buffer[2] << 16) |
                             (buffer[3] << 24);

            // First value of each vector is the dimension
            if (i == 0) {
                sift.dimension = int_value;
                i++;
                continue;
            }

            // After reading first dimension -> alloc memory once
            if (!initialized_vectors) {
                sift.initialize_vectors();
                initialized_vectors = true;
            }

            // Interpret same 4 bytes as float
            float float_value;
            memcpy(&float_value, &int_value, sizeof(float));
            sift.add_coordinate(j, float_value);
            i++;

            // When we reach 1 int + 128 floats -> next vector
            if (i == 129) {
                // Normalize the vector to unit length
                float magnitude = 0.0f;
                for (const auto& coord : sift.vectors[j]) {
                    magnitude += coord * coord;
                }
                magnitude = std::sqrt(magnitude);

                if (magnitude > 0) {
                    for (auto& coord : sift.vectors[j]) {
                        coord /= magnitude;
                    }
                }

                i = 0;   // reset index inside vector
                j++;     // move to next vector
            }
        }
    }

    return sift;
<<<<<<< HEAD
}
=======
}
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
