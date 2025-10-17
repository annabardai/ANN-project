#include <string>
#include <vector>
namespace mnist_read {

    class MNISTData {
        public:
            int magic_number;
            int no_of_items;
            int no_of_rows;
            int no_of_columns;
            
            // Declare member functions (implementations will be in .cpp file)
            void add_pixel(int j, unsigned char pixel);
            void initialize_images();

        private:
            std::vector<std::vector<unsigned char>> images;
            std::vector<unsigned char> labels;
    };
    MNISTData mnistread(const std::string& filePath);
}