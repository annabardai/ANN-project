#include <iostream>
#include <fstream>
#include <vector>
#include <set>
#include <string>
#include <numeric>
#include <cmath>
#include "distance.h"

//argument parser configuration
struct Config {
    string input_file;
    string query_file;
    string output_file;
    string type = "mnist";
    bool use_lsh = false;
    bool use_lsh = false;
    bool use_hypercube = false;
    bool use_ivfflat = false;
    bool use_ivfpq = false;
    bool range_enabled = true;

    int seed = 1;
    int k = 4;            // for LSH
    int kproj = 3;        // for Hypercube
    int l = 5;            // for LSH
    float w = 4.0;
    int M = 10;           // for Hypercube / IVF-PQ
    int probes = 2;       // for Hypercube
    int kclusters = 10;   // for IVF
    int nprobe = 2;       // for IVF
    int N = 1;            // number of nearest neighbors
    float R = 2000;       // range radius
    int nbits = 8;        // for IVF-PQ
};


//general helpers
//round_decimals(3.1415926535); // returns 3.141593
//round_decimals(2.71828, 3);   // returns 2.718
double round_decimals(double value, int decimals = 6) {
    double factor = pow(10.0, decimals);
    return round(value * factor) / factor;
}

//AF = approx_dist / true_dist
float compute_approximation_factor(double approx_dist, double true_dist) {
    return (true_dist == 0.0) ? 1.0f : static_cast<float>(approx_dist / true_dist);
}

// double get_distance(const vector<unsigned char>& a, const vector<unsigned char>& b) {
//     // Convert the vectors to doubles
//     vector<double> a_double(a.begin(), a.end());
//     vector<double> b_double(b.begin(), b.end());

//     // Call the distance function with order = 2 (Euclidean)
//     return distance::distance(a_double, b_double, 2);
// }

template<typename T>
double get_distance(const vector<T>& query, const vector<T>& point) {
    vector<double> q_double(query.begin(), query.end());
    vector<double> p_double(point.begin(), point.end());
    return distance::distance(q_double, p_double, 2);
}

float compute_recall(const vector<int>& approximate, const vector<int>& true_neighbors) {
    if (true_neighbors.empty()) return 0.0f;

    int correct = 0; // count how many approximate results are correct

    for (int a : approximate) {
        for (int t : true_neighbors) {
            if (a == t) {
                correct++; // found a match
                break;     // no need to check other true neighbors
            }
        }
    }

    return static_cast<float>(correct) / true_neighbors.size(); // fraction correct
}

template<typename T>
void write_output(const string& filename, const Config& config,
                  const vector<vector<T>>& queries,
                  const vector<vector<T>>& dataset,
                  const vector<vector<int>>& approx_results,
                  const vector<vector<int>>& true_results,
                  const vector<vector<int>>& range_results,
                  const vector<float>& afs,
                  const vector<float>& recalls,
                  float qps,
                  double t_approx_avg,
                  double t_true_avg) {

    ofstream out(filename);  // open file
    if (!out) {
        cerr << "Cannot open file: " << filename << endl;
        return;
    }

    out << "Search Results\n\n";

    // Loop through all queries
    for (size_t q = 0; q < approx_results.size(); q++) {
        out << "Query: " << q << "\n";

        // Loop through each nearest neighbor
        for (size_t n = 0; n < approx_results[q].size(); n++) {
            int approx_idx = approx_results[q][n];
            int true_idx = true_results[q][n];

            out << "Nearest neighbor-" << (n + 1) << ": " << approx_idx << "\n";

            double approx_dist = get_distance(queries[q], dataset[approx_idx]);
            double true_dist = get_distance(queries[q], dataset[true_idx]);

            out << "distanceApproximate: " << round_decimals(approx_dist) << "\n";
            out << "distanceTrue: " << round_decimals(true_dist) << "\n";
        }

        // Print neighbors within radius R if enabled
        if (config.range_enabled && !range_results[q].empty()) {
            out << "R-near neighbors:\n";
            for (int idx : range_results[q]) {
                out << idx << "\n";
            }
        }

        out << "\n"; // separate queries
    }

    // Compute average metrics
    float avg_af = 0.0f;
    for (float af : afs) avg_af += af;
    avg_af /= afs.size();

    float avg_recall = 0.0f;
    for (float r : recalls) avg_recall += r;
    avg_recall /= recalls.size();

    // Print overall statistics
    out << "Average AF: " << round_decimals(avg_af) << "\n";
    out << "Recall@N: " << round_decimals(avg_recall) << "\n";
    out << "QPS: " << round_decimals(qps, 2) << "\n";
    out << "tApproximateAverage: " << round_decimals(t_approx_avg) << "\n";
    out << "tTrueAverage: " << round_decimals(t_true_avg) << "\n";

    out.close(); // close file
}


Config parse_args(int argc, char* argv[]) {
    Config config;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "-d" && i + 1 < argc) config.input_file = argv[++i];
        else if (arg == "-q" && i + 1 < argc) config.query_file = argv[++i];
        else if (arg == "-o" && i + 1 < argc) config.output_file = argv[++i];
        else if (arg == "-type" && i + 1 < argc) config.type = argv[++i];
        else if (arg == "-k" && i + 1 < argc) config.k = atoi(argv[++i]);
        else if (arg == "-L" && i + 1 < argc) config.l = atoi(argv[++i]);
        else if (arg == "-w" && i + 1 < argc) config.w = atof(argv[++i]);
        else if (arg == "-N" && i + 1 < argc) config.N = atoi(argv[++i]);
        else if (arg == "-R" && i + 1 < argc) config.R = atof(argv[++i]);
        else if (arg == "-seed" && i + 1 < argc) config.seed = atoi(argv[++i]);
        else if (arg == "-lsh") config.use_lsh = true;
        else if (arg == "-hypercube") config.use_hypercube = true;
        else if (arg == "-ivfflat") config.use_ivfflat = true;
        else if (arg == "-ivfpq") config.use_ivfpq = true;
        else if (arg == "-range" && i + 1 < argc) {
            string val = argv[++i];
            config.range_enabled = (val == "true" || val == "TRUE" || val == "1");
        }
        else if (arg == "-kproj" && i + 1 < argc) config.kproj = atoi(argv[++i]);
        else if (arg == "-M" && i + 1 < argc) config.M = atoi(argv[++i]);
        else if (arg == "-probes" && i + 1 < argc) config.probes = atoi(argv[++i]);
        else if (arg == "-kclusters" && i + 1 < argc) config.kclusters = atoi(argv[++i]);
        else if (arg == "-nprobe" && i + 1 < argc) config.nprobe = atoi(argv[++i]);
        else if (arg == "-nbits" && i + 1 < argc) config.nbits = atoi(argv[++i]);
    }

    if (config.type == "sift" && config.R == 2000.0f) config.R = 2.0f;

    return config;
}
