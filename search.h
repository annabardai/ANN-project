#ifndef SEARCH_H
#define SEARCH_H

#include <vector>

namespace search {
    //  struct to hold a point index and its distance from query
    struct point_distance {
        int point;
        double dist;
    };
    
    std::vector<point_distance> nearest_neighbors(
        const std::vector<std::vector<double>>& points,
        const std::vector<double>& query,
        int n,
        int dimension
    );
    
    std::vector<point_distance> range_search(
        const std::vector<std::vector<double>>& points,
        const std::vector<double>& query,
        double radius,
        int dimension
    );
}

<<<<<<< HEAD
#endif // SEARCH_H
=======
#endif // SEARCH_H
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
