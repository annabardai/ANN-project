#include <iostream>
#include <vector>
#include <fstream>
#include <string>
using namespace std;

void MNISTData::initialize_images() {
    images.resize(no_of_items);
}

void MNISTData::add_pixel(int j, unsigned char pixel) {
    images[j].push_back(pixel);
}

MNISTData mnistread(const std::string& filePath) {
    MNISTData mnist;
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open file" << std::endl;
        return MNISTData();
    }

    char byte;
    int offset = 0;
    int i = 0; // used for counting pixels
    int j = 0;  // image index
    unsigned char buffer[4];
    bool initialized_images = false;

    while (input.get(byte)) {
        offset++;

        // first 16 bytes
        if (offset <= 16) {
            buffer[(offset - 1) % 4] = (unsigned char) byte;

            if (offset % 4 == 0) {
                int value = (buffer[0] << 24) | (buffer[1] << 16) | (buffer[2] << 8) | buffer[3];

                if (offset == 4) mnist.magic_number = value;
                else if (offset == 8) mnist.no_of_items = value;
                else if (offset == 12) mnist.no_of_rows = value;
                else if (offset == 16) mnist.no_of_columns = value;
            }
            continue; // keeps pixel loop clean
        }

        if (!initialized_images) {
            mnist.initialize_images();
            initialized_images = true;
        }

        mnist.add_pixel(j, (unsigned char)byte);   // stores pixel
        i++;                                       

        if (i == 784) {      // exactly 28*28 pixels
            i = 0;           // reset pixel index
            j++;            // go to next image
        }
    }

    return mnist;
}
