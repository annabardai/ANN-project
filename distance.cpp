#include "distance.h"
#include <iostream>
#include <vector>
#include <cmath>
using namespace std;

namespace distance{

// general distance function for any dimension
double distance(const vector<double>& a, const vector<double>& b, int dimension) {
    if (a.size() != b.size()) {
        cout << "Error: Vectors must be of the same length." << endl;
        return -1.0; // Indicate an error
    }

    double sum = 0.0;

    for (size_t i = 0; i < a.size(); ++i) {
        double diff = fabs(a[i] - b[i]); 
        double diff_mult = diff;

        // Raise diff to the power of dimension
        for (int j = 1; j < dimension; ++j){
            diff_mult = diff_mult * diff;
        }

        sum += diff_mult;
    }

    // Take the nth root to get final distance
    double result = pow(sum, 1.0 / dimension);
    return result;
}


double euclidean_distance(const vector<double>& a, const vector<double>& b) {
    return distance(a, b, 2);
}

<<<<<<< HEAD
} // namespace distance
=======
} // namespace distance
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
