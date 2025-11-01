#include "search.h"
#include "distance.h"
#include <vector>
#include <algorithm>
#include <iostream>

namespace search {

// Structure to compare points based on distance
struct PointDistanceComparator {
    bool operator()(const point_distance& a, const point_distance& b) const {
        return a.dist < b.dist;
    }
};

// Function to find the n nearest neighbors of a query point
std::vector<point_distance> nearest_neighbors(
    const std::vector<std::vector<double>>& points, // Dataset points
    const std::vector<double>& query,               // Query point
    int n,                                          // Number of neighbors
    int dimension                                   // Dimensionality
) {
    std::vector<point_distance> neighbors;

    // Compute distance from each point to the query
    for (size_t idx = 0; idx < points.size(); ++idx) {
        double dist = distance::distance(points[idx], query, dimension);
        neighbors.push_back({static_cast<int>(idx), dist});
    }

    // Sort all points by distance
    std::sort(neighbors.begin(), neighbors.end(), PointDistanceComparator());

    // Keep only the n closest points
    if (n < static_cast<int>(neighbors.size())) {
        neighbors.resize(n);
    }

    return neighbors;
}

// Function to find all points within a certain radius from a query point
std::vector<point_distance> range_search(
    const std::vector<std::vector<double>>& points, // Dataset points
    const std::vector<double>& query,               // Query point
    double radius,                                  // Search radius
    int dimension                                   // Dimensionality
) {
    std::vector<point_distance> results;

    // Check distance for each point
    for (size_t idx = 0; idx < points.size(); ++idx) {
        double dist = distance::distance(points[idx], query, dimension);

        // If within radius, add to results
        if (dist <= radius) {
            results.emplace_back(point_distance{static_cast<int>(idx), dist});
        }
    }

    // Sort results by distance from the query
    std::sort(results.begin(), results.end(), PointDistanceComparator());

    return results;
}

} // namespace search
