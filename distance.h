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

<<<<<<< HEAD
#endif // DISTANCE_H
=======
#endif // DISTANCE_H
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
