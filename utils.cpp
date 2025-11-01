#include "utils.h"
#include <cmath>
#include <fstream>
#include <numeric>
#include <iostream>
#include <cstdlib>
#include <algorithm>

//round a floating point 
double round_decimals(double value, int decimals) {
    double factor = std::pow(10.0, decimals);
    return std::round(value * factor) / factor;
}

// Compute approximation factor -> ratio of approximate distance to true distance
// Returns approx_dist / true_dist
float compute_approximation_factor(double approx_dist, double true_dist) {
    return (true_dist == 0.0) ? 1.0f : static_cast<float>(approx_dist / true_dist);
}

// Compute recall -> fraction of true neighbors found by approximate search
// Recall = (number of true neighbors found) / (total true neighbors)
// Returns value in [0, 1] where recall -> 1.0 is perfect
float compute_recall(const vector<int>& approximate, const vector<int>& true_neighbors) {
    if (true_neighbors.empty()) return 0.0f;

    int found = 0;
    for (int a : approximate) {
        for (int t : true_neighbors) {
            if (a == t) {
                ++found;
                break;
            }
        }
    }

    return static_cast<float>(found) / static_cast<float>(true_neighbors.size());
}

//parser for arguments for all algorithms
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
            config.range_enabled = (val == "true");
        }
        else if (arg == "-kproj" && i + 1 < argc) config.kproj = atoi(argv[++i]);
        else if (arg == "-M" && i + 1 < argc) config.M = atoi(argv[++i]);
        else if (arg == "-probes" && i + 1 < argc) config.probes = atoi(argv[++i]);
        else if (arg == "-kclusters" && i + 1 < argc) config.kclusters = atoi(argv[++i]);
        else if (arg == "-nprobe" && i + 1 < argc) config.nprobe = atoi(argv[++i]);
        else if (arg == "-nbits" && i + 1 < argc) config.nbits = atoi(argv[++i]);
        else if (arg == "-max_queries" && i + 1 < argc) config.max_queries = atoi(argv[++i]);
<<<<<<< HEAD
        else if (arg == "-max_train" && i + 1 < argc) config.max_train = atoi(argv[++i]);
=======
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    }

    // for sift defaults
    if (config.type == "sift" && config.R == 2000.0f) config.R = 2.0f;

    return config;
}

// write results function
template<typename T>
void write_results(const string& filename, const Config& config,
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

    // Open output file
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cout << "Error: Could not open output file " << filename << std::endl;
        return;
    }

    // detect method name
    string method_name;
    if (config.use_lsh) {
        method_name = "LSH";
    } else if (config.use_hypercube) {
        method_name = "Hypercube";
    } else if (config.use_ivfflat) {
        method_name = "IVFFlat";
    } else if (config.use_ivfpq) {
        method_name = "IVFPQ";
    } else {
        method_name = "Unknown";
    }

    out << method_name << "\n";

    // Write per-query results in the required format
    for (size_t q = 0; q < approx_results.size(); q++) {
        out << "Query: " << q << "\n";

        // Write nearest neighbors for this query
        size_t num_neighbors = std::min(size_t(config.N), std::min(approx_results[q].size(), true_results[q].size()));
        for (size_t i = 0; i < num_neighbors; i++) {
            out << "Nearest neighbor-" << (i+1) << ": " << approx_results[q][i] << "\n";

            // Compute and write approximate distance
            double dist_approx = get_distance(queries[q], dataset[approx_results[q][i]]);
            out << "distanceApproximate: " << round_decimals(dist_approx) << "\n";

            // Compute and write true distance
            double dist_true = get_distance(queries[q], dataset[true_results[q][i]]);
            out << "distanceTrue: " << round_decimals(dist_true) << "\n";
        }

        // Write range search results if enabled
        if (config.range_enabled) {
            out << "R-near neighbors:\n";
            for (size_t i = 0; i < range_results[q].size(); i++) {
                out << range_results[q][i] << "\n";
            }
        }
    }

    // Write summary metrics at the end
    float avg_af = std::accumulate(afs.begin(), afs.end(), 0.0f) / afs.size();
    float avg_recall = std::accumulate(recalls.begin(), recalls.end(), 0.0f) / recalls.size();

    out << "Average AF: " << round_decimals(avg_af) << "\n";
    out << "Recall@" << config.N << ": " << round_decimals(avg_recall) << "\n";
    out << "QPS: " << round_decimals(qps) << "\n";
    out << "tApproximateAverage: " << round_decimals(t_approx_avg) << "\n";
    out << "tTrueAverage: " << round_decimals(t_true_avg) << "\n";

    out.close();
}

// template declarations
template void write_results<float>(const string&, const Config&,
                                   const vector<vector<float>>&,
                                   const vector<vector<float>>&,
                                   const vector<vector<int>>&,
                                   const vector<vector<int>>&,
                                   const vector<vector<int>>&,
                                   const vector<float>&,
                                   const vector<float>&,
                                   float, double, double);

template void write_results<unsigned char>(const string&, const Config&,
                                          const vector<vector<unsigned char>>&,
                                          const vector<vector<unsigned char>>&,
                                          const vector<vector<int>>&,
                                          const vector<vector<int>>&,
                                          const vector<vector<int>>&,
                                          const vector<float>&,
                                          const vector<float>&,
                                          float, double, double);
