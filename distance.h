#ifndef DISTANCE_H
#define DISTANCE_H

#include <iostream>
#include <vector>
#include <cmath>
using namespace std;

namespace distance{
   double distance(const vector<double>& a, const vector<double>& b, int dimension);

   // Euclidean distance (L2 norm): sqrt(sum((a[i] - b[i])^2))
   double euclidean_distance(const vector<double>& a, const vector<double>& b);
}

#endif // DISTANCE_H
