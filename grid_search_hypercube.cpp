#include "utils.h"
#include "common_utils.h"
#include "mnist_read.h"
#include "SIFTData.h"
#include "hypercube.h"
#include <chrono>
#include <iomanip>
#include <fstream>
#include <algorithm>

using namespace std;
using namespace std::chrono;
<<<<<<< HEAD
=======
using namespace common_utils;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

struct GridSearchResult {
    int kproj;
    int M;
    int probes;
    float w;
    float avg_recall;
    float avg_af;
    double avg_query_time_ms;
    float qps;
    double indexing_time_s;
};

void run_grid_search_mnist(const string& train_file, const string& test_file,
                           const string& output_file, int N, int num_queries, int seed) {
    cout << "Loading MNIST data..." << endl;
    MNISTData train = mnistread(train_file);
    MNISTData test = mnistread(test_file);
    cout << "Dataset: " << train.no_of_items << " images" << endl;
    cout << "Queries: " << test.no_of_items << " images" << endl;

    if (num_queries > test.no_of_items) {
        num_queries = test.no_of_items;
    }
    cout << "Testing with " << num_queries << " queries" << endl;


    vector<int> kproj_values = {8, 10, 12, 14};  // Smaller kproj for better coverage
    vector<int> M_values = {500, 1000};        // More candidates
    vector<int> probes_values = {50, 100, 200};  // Many more probes
    vector<float> w_values = {256,1000};    // Mid-range w values

    // Number of hypercube bits (f vector size)
        // vector<int> kproj_values = {12, 14, 16};  

        // // Max candidates per query
        // vector<int> M_values = {500, 1000};       

        // // Number of hypercube vertices to probe
        // vector<int> probes_values = {100, 200, 400};  

        // // LSH window size
        // vector<float> w_values = {16, 32, 64};   


    vector<GridSearchResult> results;
    int total_experiments = kproj_values.size() * M_values.size() * probes_values.size() * w_values.size();
    int current_experiment = 0;

    cout << "\nStarting grid search with " << total_experiments << " parameter combinations..." << endl;
    cout << "Parameters: N=" << N << ", seed=" << seed << endl;
    cout << "kproj_values: "; for(auto v:kproj_values) cout << v << " "; cout << endl;
    cout << "M_values: "; for(auto v:M_values) cout << v << " "; cout << endl;
    cout << "probes_values: "; for(auto v:probes_values) cout << v << " "; cout << endl;
    cout << "w_values: "; for(auto v:w_values) cout << v << " "; cout << endl;
    cout << "\n" << string(80, '=') << endl;

    for (int kproj : kproj_values) {
        for (int M : M_values) {
            for (int probes : probes_values) {
                for (float w : w_values) {
                    current_experiment++;
                    cout << "\n[" << current_experiment << "/" << total_experiments << "] ";
                    cout << "Testing kproj=" << kproj << ", M=" << M << ", probes=" << probes << ", w=" << w << endl;

                    // Build Hypercube index
                    auto t_index_start = high_resolution_clock::now();
                    hypercube::Hypercube<unsigned char> hc_index(
                        train.get_images(), N, M, 784, kproj, w, 0, probes, seed
                    );
                    auto t_index_end = high_resolution_clock::now();
                    double indexing_time = duration<double>(t_index_end - t_index_start).count();

                    // Run queries
                    vector<float> recalls;
                    vector<float> afs;
                    double total_query_time = 0.0;

                    for (int q = 0; q < num_queries; q++) {
                        // Approximate search
                        auto t_start = high_resolution_clock::now();
                        vector<search::point_distance> approx_results = hc_index.n_nearest_neighbors(test.get_images()[q]);
                        auto t_end = high_resolution_clock::now();
                        total_query_time += duration<double>(t_end - t_start).count();

                        // Convert to indices
<<<<<<< HEAD
                        vector<int> approx = common_utils::extract_point_indices(approx_results);

                        // Ground truth (brute force)
                        vector<int> truth = common_utils::compute_true_knn(test.get_images()[q], train.get_images(), N);
=======
                        vector<int> approx = extract_point_indices(approx_results);

                        // Ground truth (brute force)
                        vector<int> truth = compute_true_knn(test.get_images()[q], train.get_images(), N);
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

                        // Compute metrics
                        float recall = compute_recall(approx, truth);
                        recalls.push_back(recall);

                        float af = 1.0f;
                        if (!approx.empty() && !truth.empty()) {
                            double d_approx = get_distance(test.get_images()[q], train.get_images()[approx[0]]);
                            double d_true = get_distance(test.get_images()[q], train.get_images()[truth[0]]);
                            af = compute_approximation_factor(d_approx, d_true);
                        }
                        afs.push_back(af);
                    }

                    // Calculate averages
<<<<<<< HEAD
                    float avg_recall = common_utils::compute_avg_recall(recalls);
                    float avg_af = common_utils::compute_avg_af(afs);
                    double avg_query_time_ms = common_utils::compute_avg_query_time_ms(total_query_time, num_queries);
                    float qps = common_utils::compute_qps(num_queries, total_query_time);
=======
                    float avg_recall = compute_avg_recall(recalls);
                    float avg_af = compute_avg_af(afs);
                    double avg_query_time_ms = compute_avg_query_time_ms(total_query_time, num_queries);
                    float qps = compute_qps(num_queries, total_query_time);
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

                    cout << "  Results: Recall=" << fixed << setprecision(4) << avg_recall
                         << ", AF=" << avg_af
                         << ", QPS=" << setprecision(1) << qps
                         << ", Query_time=" << setprecision(3) << avg_query_time_ms << "ms"
                         << ", Index_time=" << setprecision(2) << indexing_time << "s" << endl;

                    results.push_back({kproj, M, probes, w, avg_recall, avg_af, avg_query_time_ms, qps, indexing_time});
                }
            }
        }
    }

    sort(results.begin(), results.end(), [](const GridSearchResult& a, const GridSearchResult& b) {
        return a.avg_recall > b.avg_recall;
    });

    cout << "\n" << string(80, '=') << endl;
    cout << "Grid search complete! Writing results to " << output_file << endl;

    ofstream out(output_file);
    out << "kproj,M,probes,w,avg_recall,avg_af,avg_query_time_ms,qps,indexing_time_s" << endl;
    for (const auto& r : results) {
        out << r.kproj << "," << r.M << "," << r.probes << "," << r.w << ","
            << fixed << setprecision(6) << r.avg_recall << ","
            << r.avg_af << ","
            << r.avg_query_time_ms << ","
            << r.qps << ","
            << r.indexing_time_s << endl;
    }
    out.close();

    // Print top 10 results
    cout << "\nTop 10 parameter combinations (by recall):" << endl;
<<<<<<< HEAD
    common_utils::print_separator(80, '-');
    cout << "Rank |kproj| M  |probe|  w  | Recall |  AF   |  QPS  | Q.Time(ms)" << endl;
    common_utils::print_separator(80, '-');
=======
    print_separator(80, '-');
    cout << "Rank |kproj| M  |probe|  w  | Recall |  AF   |  QPS  | Q.Time(ms)" << endl;
    print_separator(80, '-');
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    for (int i = 0; i < min(10, (int)results.size()); i++) {
        const auto& r = results[i];
        cout << setw(4) << (i+1) << " | "
             << setw(3) << r.kproj << " | "
             << setw(3) << r.M << " | "
             << setw(3) << r.probes << " | "
             << setw(4) << fixed << setprecision(0) << r.w << " | "
             << setw(6) << setprecision(4) << r.avg_recall << " | "
             << setw(5) << setprecision(3) << r.avg_af << " | "
             << setw(5) << setprecision(0) << r.qps << " | "
             << setw(9) << setprecision(3) << r.avg_query_time_ms << endl;
    }
<<<<<<< HEAD
    common_utils::print_separator(80, '-');
=======
    print_separator(80, '-');
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
}

void run_grid_search_sift(const string& train_file, const string& test_file,
                          const string& output_file, int N, int num_queries, int seed) {
    cout << "Loading SIFT data..." << endl;
    SIFTData train = siftread(train_file);
    SIFTData test = siftread(test_file);
    cout << "Dataset: " << train.no_of_vectors << " vectors" << endl;
    cout << "Queries: " << test.no_of_vectors << " vectors" << endl;

    if (num_queries > test.no_of_vectors) {
        num_queries = test.no_of_vectors;
    }
    cout << "Testing with " << num_queries << " queries" << endl;

   
    vector<int> kproj_values = {8, 10, 12};           
    vector<int> M_values = {1000, 5000, 10000, 20000};  
    vector<int> probes_values = {50, 100, 200, 500}; 
    vector<float> w_values = {0.1, 0.25, 0.5, 1.0, 2.0};  

    vector<GridSearchResult> results;
    int total_experiments = kproj_values.size() * M_values.size() * probes_values.size() * w_values.size();
    int current_experiment = 0;

    cout << "\nStarting grid search with " << total_experiments << " parameter combinations..." << endl;
    cout << "Parameters: N=" << N << ", seed=" << seed << endl;
    cout << "kproj_values: "; for(auto v:kproj_values) cout << v << " "; cout << endl;
    cout << "M_values: "; for(auto v:M_values) cout << v << " "; cout << endl;
    cout << "probes_values: "; for(auto v:probes_values) cout << v << " "; cout << endl;
    cout << "w_values: "; for(auto v:w_values) cout << v << " "; cout << endl;
    cout << "\n" << string(80, '=') << endl;

    for (int kproj : kproj_values) {
        for (int M : M_values) {
            for (int probes : probes_values) {
                for (float w : w_values) {
                    current_experiment++;
                    cout << "\n[" << current_experiment << "/" << total_experiments << "] ";
                    cout << "Testing kproj=" << kproj << ", M=" << M << ", probes=" << probes << ", w=" << w << endl;

                    // Build Hypercube index
                    auto t_index_start = high_resolution_clock::now();
                    hypercube::Hypercube<float> hc_index(
                        train.vectors, N, M, 128, kproj, w, 0, probes, seed
                    );
                    auto t_index_end = high_resolution_clock::now();
                    double indexing_time = duration<double>(t_index_end - t_index_start).count();

                    // Run queries
                    vector<float> recalls;
                    vector<float> afs;
                    double total_query_time = 0.0;

                    for (int q = 0; q < num_queries; q++) {
                        // Approximate search
                        auto t_start = high_resolution_clock::now();
                        vector<search::point_distance> approx_results = hc_index.n_nearest_neighbors(test.vectors[q]);
                        auto t_end = high_resolution_clock::now();
                        total_query_time += duration<double>(t_end - t_start).count();

                        // Convert to indices
<<<<<<< HEAD
                        vector<int> approx = common_utils::extract_point_indices(approx_results);

                        // Ground truth (brute force)
                        vector<int> truth = common_utils::compute_true_knn(test.vectors[q], train.vectors, N);
=======
                        vector<int> approx = extract_point_indices(approx_results);

                        // Ground truth (brute force)
                        vector<int> truth = compute_true_knn(test.vectors[q], train.vectors, N);
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

                        // Compute metrics
                        float recall = compute_recall(approx, truth);
                        recalls.push_back(recall);

                        float af = 1.0f;
                        if (!approx.empty() && !truth.empty()) {
                            double d_approx = get_distance(test.vectors[q], train.vectors[approx[0]]);
                            double d_true = get_distance(test.vectors[q], train.vectors[truth[0]]);
                            af = compute_approximation_factor(d_approx, d_true);
                        }
                        afs.push_back(af);
                    }

                    // Calculate averages
<<<<<<< HEAD
                    float avg_recall = common_utils::compute_avg_recall(recalls);
                    float avg_af = common_utils::compute_avg_af(afs);
                    double avg_query_time_ms = common_utils::compute_avg_query_time_ms(total_query_time, num_queries);
                    float qps = common_utils::compute_qps(num_queries, total_query_time);
=======
                    float avg_recall = compute_avg_recall(recalls);
                    float avg_af = compute_avg_af(afs);
                    double avg_query_time_ms = compute_avg_query_time_ms(total_query_time, num_queries);
                    float qps = compute_qps(num_queries, total_query_time);
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

                    cout << "  Results: Recall=" << fixed << setprecision(4) << avg_recall
                         << ", AF=" << avg_af
                         << ", QPS=" << setprecision(1) << qps
                         << ", Query_time=" << setprecision(3) << avg_query_time_ms << "ms"
                         << ", Index_time=" << setprecision(2) << indexing_time << "s" << endl;

                    results.push_back({kproj, M, probes, w, avg_recall, avg_af, avg_query_time_ms, qps, indexing_time});
                }
            }
        }
    }

    // Sort by recall (descending) and write to CSV
    sort(results.begin(), results.end(), [](const GridSearchResult& a, const GridSearchResult& b) {
        return a.avg_recall > b.avg_recall;
    });

    cout << "\n" << string(80, '=') << endl;
    cout << "Grid search complete! Writing results to " << output_file << endl;

    ofstream out(output_file);
    out << "kproj,M,probes,w,avg_recall,avg_af,avg_query_time_ms,qps,indexing_time_s" << endl;
    for (const auto& r : results) {
        out << r.kproj << "," << r.M << "," << r.probes << "," << r.w << ","
            << fixed << setprecision(6) << r.avg_recall << ","
            << r.avg_af << ","
            << r.avg_query_time_ms << ","
            << r.qps << ","
            << r.indexing_time_s << endl;
    }
    out.close();

    // Print top 10 results
    cout << "\nTop 10 parameter combinations (by recall):" << endl;
<<<<<<< HEAD
    common_utils::print_separator(80, '-');
    cout << "Rank |kproj| M  |probe|  w  | Recall |  AF   |  QPS  | Q.Time(ms)" << endl;
    common_utils::print_separator(80, '-');
=======
    print_separator(80, '-');
    cout << "Rank |kproj| M  |probe|  w  | Recall |  AF   |  QPS  | Q.Time(ms)" << endl;
    print_separator(80, '-');
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    for (int i = 0; i < min(10, (int)results.size()); i++) {
        const auto& r = results[i];
        cout << setw(4) << (i+1) << " | "
             << setw(3) << r.kproj << " | "
             << setw(3) << r.M << " | "
             << setw(3) << r.probes << " | "
             << setw(4) << fixed << setprecision(1) << r.w << " | "
             << setw(6) << setprecision(4) << r.avg_recall << " | "
             << setw(5) << setprecision(3) << r.avg_af << " | "
             << setw(5) << setprecision(0) << r.qps << " | "
             << setw(9) << setprecision(3) << r.avg_query_time_ms << endl;
    }
<<<<<<< HEAD
    common_utils::print_separator(80, '-');
=======
    print_separator(80, '-');
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:" << endl;
        cout << "  " << argv[0] << " -type mnist -d <train_file> -q <test_file> -o <output_csv> [-N <int>] [-nq <int>] [-seed <int>]" << endl;
        cout << "  " << argv[0] << " -type sift -d <train_file> -q <test_file> -o <output_csv> [-N <int>] [-nq <int>] [-seed <int>]" << endl;
        cout << "\nOptions:" << endl;
        cout << "  -type     Dataset type: mnist or sift (required)" << endl;
        cout << "  -d        Training data file (required)" << endl;
        cout << "  -q        Query data file (required)" << endl;
        cout << "  -o        Output CSV file (required)" << endl;
        cout << "  -N        Number of neighbors to find (default: 1)" << endl;
        cout << "  -nq       Number of queries to test (default: 100)" << endl;
        cout << "  -seed     Random seed (default: 1)" << endl;
        return 1;
    }

    string type = "";
    string train_file = "";
    string test_file = "";
    string output_file = "";
    int N = 1;
    int num_queries = 100;
    int seed = 1;

    // Parse arguments
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "-type" && i + 1 < argc) {
            type = argv[++i];
        } else if (arg == "-d" && i + 1 < argc) {
            train_file = argv[++i];
        } else if (arg == "-q" && i + 1 < argc) {
            test_file = argv[++i];
        } else if (arg == "-o" && i + 1 < argc) {
            output_file = argv[++i];
        } else if (arg == "-N" && i + 1 < argc) {
            N = atoi(argv[++i]);
        } else if (arg == "-nq" && i + 1 < argc) {
            num_queries = atoi(argv[++i]);
        } else if (arg == "-seed" && i + 1 < argc) {
            seed = atoi(argv[++i]);
        }
    }

    // Validate arguments
<<<<<<< HEAD
    if (!common_utils::validate_required_files(train_file, test_file, output_file)) {
=======
    if (!validate_required_files(train_file, test_file, output_file)) {
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        cout << "Error: Missing required arguments" << endl;
        return 1;
    }

<<<<<<< HEAD
    if (!common_utils::validate_dataset_type(type)) {
=======
    if (!validate_dataset_type(type)) {
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        cout << "Error: type must be 'mnist' or 'sift'" << endl;
        return 1;
    }

    cout << "========================================" << endl;
    cout << "Hypercube Grid Search" << endl;
    cout << "========================================" << endl;
    cout << "Dataset type: " << type << endl;
    cout << "Training file: " << train_file << endl;
    cout << "Query file: " << test_file << endl;
    cout << "Output file: " << output_file << endl;
    cout << "N (neighbors): " << N << endl;
    cout << "Num queries: " << num_queries << endl;
    cout << "Seed: " << seed << endl;
    cout << "========================================\n" << endl;

    if (type == "mnist") {
        run_grid_search_mnist(train_file, test_file, output_file, N, num_queries, seed);
    } else if (type == "sift") {
        run_grid_search_sift(train_file, test_file, output_file, N, num_queries, seed);
    }

    cout << "\nDone!" << endl;
    return 0;
}
