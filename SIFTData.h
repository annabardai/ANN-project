#include <vector>
#include <string>

class SIFTData {
public:
    int dimension;                  // normally 128
    int no_of_vectors;              // number of SIFT feature vectors in the file
    std::vector<std::vector<float>> vectors; // stores all vectors

    void initialize_vectors();
    void add_coordinate(int j, float coordinate);
};

SIFTData siftread(const std::string& filePath);
void printSIFT(const SIFTData& sift, int limit);
