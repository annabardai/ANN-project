#include <iostream>
#include <vector>
#include <cmath>
using namespace std;

namespace distance{
double distance(const vector<double>& a, const vector<double>& b, int dimension) {
    if (a.size() != b.size()) {
        cerr << "Error: Vectors must be of the same length." << endl;
        return -1.0; // Indicate an error
    }
    
    double sum = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        double diff = a[i] - b[i];
        double diff_mult = diff;
        for (int j=1; j < dimension; ++j){
            diff_mult = diff_mult * diff;
        }
        sum += diff_mult;
    }
    double result = pow(sum, 1.0 / dimension); // nth root
    return result;
}
} // namespace distance