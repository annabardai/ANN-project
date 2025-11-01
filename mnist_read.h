#include <string>
#include <vector>


    class MNISTData {
        public:
            int magic_number;
            int no_of_items;
            int no_of_rows;
            int no_of_columns;
            void add_pixel(int j, unsigned char pixel);
            void initialize_images();
            const std::vector<std::vector<unsigned char>>& get_images() const {
                return images;
            }

        private:
            std::vector<std::vector<unsigned char>> images;
    };
    MNISTData mnistread(const std::string& filePath);
