#include <iostream>
#include <vector>
#include <fstream>
#include <string>
using namespace std;


namespace mnist_read {

class MNISTData {
    public:
        MNISTData(){
            
        };
        ~MNISTData(){
            
        };
        int magic_number;
        int no_of_items;
        int no_of_rows;
        int no_of_columns;

        void add_pixel(int j, unsigned char pixel) {
            images[j].push_back(pixel);
        }
        void initialize_images() {
            images.resize(no_of_items);  // Creates no_of_items empty vectors
        }
    private:
        vector<vector<unsigned char>> images;
        vector<unsigned char> labels;
    
    };

MNISTData mnistread(const std::string& filePath) {
    MNISTData mnist;
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open file" << std::endl;
        return MNISTData();
    }
    char byte;
    int offset = 0;
    int i = 0;
    int j = 0;
    unsigned char buffer[784];
    bool initialized_images = false;   
    while (input.get(byte)) {
        
        buffer[i] = byte; // Process each byte (e.g., print it)
        offset++;
        i++;
        if (offset <= 16 && i == 4) {
            int value = ( (unsigned char) buffer[0] << 24) | ( (unsigned char)buffer[1] << 16) | ( (unsigned char)buffer[2] << 8) | ( (unsigned char) buffer[3]); //big endian to integer
            
            i = 0; // Reset for next integer
            if (offset == 4) {
                mnist.magic_number = value;
                std::cout << "Magic Number: " << mnist.magic_number << std::endl;
            } else if (offset == 8) {
                mnist.no_of_items = value;
                std::cout << "Number of Items: " << mnist.no_of_items << std::endl;
            } else if (offset == 12) {
                mnist.no_of_rows = value;
                std::cout << "Number of Rows: " << mnist.no_of_rows << std::endl;
            } else if (offset == 16) {
                mnist.no_of_columns = value;
                std::cout << "Number of Columns: " << mnist.no_of_columns << std::endl;
            }
        }
        if (offset > 16 && i == 784) { // reading images pixel, move to next image
            if (!initialized_images) {
                mnist.initialize_images();
                initialized_images = true;
            }

            mnist.add_pixel(j, (unsigned char) byte);
            i = 0; // Reset for next row
            j++; //next row
            
        }
        else if (offset > 16) { // reading images' pixels
            if (!initialized_images) {
                mnist.initialize_images();
                initialized_images = true;
            }
            mnist.add_pixel(j, (unsigned char) byte);
            
        }

    }
    return mnist;
}
}