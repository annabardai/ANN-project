#include "utils.h"
#include "mnist_read.h"
#include "SIFTData.h"
#include "lsh.h"
#include "hypercube.h"
#include "ivfflat.h"
#include "ivfpq.h"
#include "search.h"
#include <chrono>
#include <iomanip>
using namespace std::chrono;

// Helper function declarations
template<typename T>
void process_queries(const Config& config, 
                    const vector<vector<T>>& train_data,
                    const vector<vector<T>>& test_data,
                    int num_queries,
                    auto& index,
                    const string& algorithm_name);

template<typename T>
void process_queries_lsh(const Config& config,
                        const vector<vector<T>>& train_data,
                        const vector<vector<T>>& test_data,
                        int num_queries,
                        lsh<T>& lsh_index);

void print_progress(int current, int total, double elapsed, const vector<float>& recalls, int N);
void print_results(const vector<float>& afs, const vector<float>& recalls, float qps, double t_approx_avg, double t_true_avg);
void optimize_kclusters(const Config& config, const vector<vector<double>>& train_data);

int main(int argc, char* argv[]) {
    // Parse command-line arguments
    Config config = parse_args(argc, argv);
    printf("Parsed arguments.\n");

    // Set default M=16 for IVFPQ if not specified
    if (config.use_ivfpq && config.M == 10) {
        config.M = 16;
    }

    // Validate arguments
    if (config.input_file.empty() || config.query_file.empty() ||
        config.output_file.empty() || (!config.use_lsh && !config.use_hypercube && !config.use_ivfflat && !config.use_ivfpq)) {
        cout << "Usage: ./search –d <input file> –q <query file> –k <int> -L <int> "
             << "-w <double> -ο <output file> -Ν <number of nearest> -R <radius> "
             << "-type <flag> -lsh -range <true|false>" << endl;
        cout << "Or: ./search –d <input file> –q <query file> –kproj <int> -w <double> -M <int> "
             << "-probes <int> -ο <output file> -Ν <number of nearest> -R <radius> "
             << "-type <flag> -range <true|false> -hypercube" << endl;
        cout << "Or: ./search –d <input file> –q <query file> –kclusters <int> -nprobe <int> "
             << "-ο <output file> -Ν <number of nearest> -R <radius> "
             << "-type <flag> -range <true|false> -ivfflat –seed <int> " << endl;
        cout << "Or: ./search –d <input file> –q <query file> –kclusters <int> -nprobe <int> -M <int> "
             << "-ο <output file> -Ν <number of nearest> -R <radius> -nbits <int> "
             << "-type <flag> -range <true|false> -ivfpq –seed <int> " << endl;
        return 1;
    }
    
    // Print configuration
    if (config.use_lsh) {
        cout << "=== LSH Search ===" << endl;
        cout << "Type: " << config.type << endl;
        cout << "Parameters: seed=" << config.seed << ", k=" << config.k
             << ", l=" << config.l << ", w=" << config.w << endl;
        cout << "Query: N=" << config.N << ", R=" << config.R
             << ", range=" << (config.range_enabled ? "true" : "false") << endl;
    } else if (config.use_hypercube) {
        cout << "=== Hypercube Search ===" << endl;
        cout << "Type: " << config.type << endl;
        cout << "Parameters: kproj=" << config.kproj << ", M=" << config.M
             << ", probes=" << config.probes << ", w=" << config.w << endl;
        cout << "Query: N=" << config.N << ", R=" << config.R
             << ", range=" << (config.range_enabled ? "true" : "false") << endl;
    } else if (config.use_ivfflat) {
        cout << "=== IVFFlat Search ===" << endl;
        cout << "Type: " << config.type << endl;
        cout << "Parameters: seed=" << config.seed << ", kclusters=" << config.kclusters
             << ", nprobe=" << config.nprobe;
    } else if (config.use_ivfpq) {
        cout << "=== IVFPQ Search ===" << endl;
        cout << "Type: " << config.type << endl;
        cout << "Parameters: seed=" << config.seed << ", kclusters=" << config.kclusters
             << ", nprobe=" << config.nprobe << ", M=" << config.M
             << ", nbits=" << config.nbits << " (2^" << config.nbits << "=" << (1 << config.nbits) << " clusters)";
    }
    cout << endl << "Query: N=" << config.N << ", R=" << config.R
         << ", range=" << (config.range_enabled ? "true" : "false") << endl << endl;
    
    // MNIST
    if (config.type == "mnist") {
<<<<<<< HEAD
        cout << "Loading MNIST..." << endl;
=======
        cout << "Loading MNIST" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        MNISTData train = mnistread(config.input_file);
        MNISTData test = mnistread(config.query_file);
        cout << "Dataset: " << train.no_of_items << " images" << endl;
        cout << "Queries: " << test.no_of_items << " images" << endl;

<<<<<<< HEAD
        // Apply max_train limit
        int num_train = train.no_of_items;
        if (config.max_train > 0 && config.max_train < num_train) {
            train.no_of_items = config.max_train;
            cout << "Processing first " << train.no_of_items << " train data only (early stopping)" << endl;
        }
=======
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        // Apply max_queries limit
        int num_queries = test.no_of_items;
        if (config.max_queries > 0 && config.max_queries < num_queries) {
            num_queries = config.max_queries;
            cout << "Processing first " << num_queries << " queries only (early stopping)" << endl;
        }

        if (config.use_hypercube) {
<<<<<<< HEAD
            cout << "Building Hypercube index..." << endl;
=======
            cout << "Starting Hypercube index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            hypercube::Hypercube<unsigned char> hc(train.get_images(), config.N, config.M, 784, config.kproj,
                                   config.w, static_cast<int>(config.R), config.probes, config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.get_images(), test.get_images(), num_queries, hc, "Hypercube");
            
        } else if (config.use_lsh) {
<<<<<<< HEAD
            cout << "Building LSH index..." << endl;
=======
            cout << "Starting LSH index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            lsh<unsigned char> lsh_index(784, config.w, config.k, config.l, config.seed);
            lsh_index.index(train.get_images());
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries_lsh(config, train.get_images(), test.get_images(), num_queries, lsh_index);
            
        } else if (config.use_ivfflat) {
                vector<vector<double>> train_double;
                for (const auto& img : train.get_images()) {
                    train_double.emplace_back(img.begin(), img.end());
                }
                optimize_kclusters(config, train_double);

<<<<<<< HEAD
            cout << "Building IVFFlat index..." << endl;
=======
            cout << "starting " << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            ivfflat::IVFFlat<unsigned char> ivf_index(train.get_images(), config.N,
                                                      config.kclusters, config.nprobe,
                                                      static_cast<int>(config.R), config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.get_images(), test.get_images(), num_queries, ivf_index, "IVFFlat");
            
        } else if (config.use_ivfpq) {
                vector<vector<double>> train_double;
                for (const auto& img : train.get_images()) {
                    train_double.emplace_back(img.begin(), img.end());
                }
                optimize_kclusters(config, train_double);
<<<<<<< HEAD
            cout << "Building IVFPQ index..." << endl;
=======
            cout << "Starting IVFPQ index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            ivfpq::IVFPQ<unsigned char> ivfpq_index(train.get_images(), config.N,
                                                    config.kclusters, config.nprobe, config.M,
                                                    config.nbits, static_cast<int>(config.R), config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.get_images(), test.get_images(), num_queries, ivfpq_index, "IVFPQ");
        }
    }
    // SIFT
    else if (config.type == "sift") {
<<<<<<< HEAD
        cout << "Loading SIFT..." << endl;
=======
        cout << "Loading SIFT" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        SIFTData train = siftread(config.input_file);
        SIFTData test = siftread(config.query_file);
        cout << "Dataset: " << train.no_of_vectors << " vectors" << endl;
        cout << "Queries: " << test.no_of_vectors << " vectors" << endl;

<<<<<<< HEAD
        // Apply max_train limit
        int num_train = train.no_of_vectors;
        if (config.max_train > 0 && config.max_train < num_train) {
            train.no_of_vectors = config.max_train;
            cout << "Processing first " << train.no_of_vectors << " train data only (early stopping)" << endl;
        }
=======
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        // Apply max_queries limit
        int num_queries = test.no_of_vectors;
        if (config.max_queries > 0 && config.max_queries < num_queries) {
            num_queries = config.max_queries;
            cout << "Processing first " << num_queries << " queries only (early stopping)" << endl;
        }

        if (config.use_hypercube) {
<<<<<<< HEAD
            cout << "Building Hypercube index..." << endl;
=======
            cout << "Starting Hypercube index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            hypercube::Hypercube<float> hc(train.vectors, config.N, config.M, 128, config.kproj,
                                   config.w, static_cast<int>(config.R), config.probes, config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.vectors, test.vectors, num_queries, hc, "Hypercube");
            
        } else if (config.use_lsh) {
<<<<<<< HEAD
            cout << "Building LSH index..." << endl;
=======
            cout << "Starting LSH index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            lsh<float> lsh_index(128, config.w, config.k, config.l, config.seed);
            lsh_index.index(train.vectors);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries_lsh(config, train.vectors, test.vectors, num_queries, lsh_index);
            
        } else if (config.use_ivfflat) {
                vector<vector<double>> train_double;
                for (const auto& vec : train.vectors) {
                    train_double.emplace_back(vec.begin(), vec.end());
                }
                optimize_kclusters(config, train_double);

<<<<<<< HEAD
            cout << "Building IVFFlat index..." << endl;
=======
            cout << "Starting IVFFlat index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            ivfflat::IVFFlat<float> ivf_index(train.vectors, config.N,
                                              config.kclusters, config.nprobe,
                                              static_cast<int>(config.R), config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.vectors, test.vectors, num_queries, ivf_index, "IVFFlat");
            
        } else if (config.use_ivfpq) {
                vector<vector<double>> train_double;
                for (const auto& vec : train.vectors) {
                    train_double.emplace_back(vec.begin(), vec.end());
                }
                optimize_kclusters(config, train_double);

<<<<<<< HEAD
            cout << "Building IVFPQ index..." << endl;
=======
            cout << "Starting IVFPQ index" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
            auto t_start = chrono::high_resolution_clock::now();
            ivfpq::IVFPQ<float> ivfpq_index(train.vectors, config.N,
                                            config.kclusters, config.nprobe, config.M,
                                            config.nbits, static_cast<int>(config.R), config.seed);
            auto t_end = chrono::high_resolution_clock::now();
            cout << "Indexing time: " << chrono::duration<double>(t_end - t_start).count() << "s" << endl;
            
            process_queries(config, train.vectors, test.vectors, num_queries, ivfpq_index, "IVFPQ");
        }
    }
    else {
        cout << "Unknown type: " << config.type << endl;
        return 1;
    }
    
    cout << "\nOutput written to: " << config.output_file << endl;
    cout << "Done!" << endl;
    
    return 0;
}

// Helper function implementations
void optimize_kclusters(const Config& config, const vector<vector<double>>& train_data) {
<<<<<<< HEAD
    cout << "Optimizing kclusters using silhouette score..." << endl;
=======
    cout << "Optimizing kclusters using silhouette score" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    int optimal_k = kmeans::find_optimal_k(train_data, 10, 100, config.seed);
    const_cast<Config&>(config).kclusters = optimal_k; // Need to modify config
    cout << "Using optimal kclusters: " << config.kclusters << endl;
}

void print_progress(int current, int total, double elapsed, const vector<float>& recalls, int N) {
    double avg_time_per_query = elapsed / current;
    double estimated_remaining = avg_time_per_query * (total - current - 1);
    float progress_pct = 100.0f * current / total;
    float recall_so_far = accumulate(recalls.begin(), recalls.end(), 0.0f) / recalls.size();

    cout << "  Progress: " << current << "/" << total
         << " (" << fixed << setprecision(1) << progress_pct << "%), "
         << "Recall@" << N << ": " << setprecision(3) << recall_so_far
         << ", Est. time remaining: " << setprecision(1) << estimated_remaining << "s"
         << endl;
}

void print_results(const vector<float>& afs, const vector<float>& recalls, float qps, double t_approx_avg, double t_true_avg) {
    cout << "\nResults:" << endl;
    cout << "  Average AF: " << accumulate(afs.begin(), afs.end(), 0.0f) / afs.size() << endl;
    cout << "  Recall@" << recalls.size() << ": " << accumulate(recalls.begin(), recalls.end(), 0.0f) / recalls.size() << endl;
    cout << "  QPS: " << qps << endl;
    cout << "  Speedup: " << (t_true_avg / t_approx_avg) << "x" << endl;
}

template<typename T>
void process_queries(const Config& config, 
                    const vector<vector<T>>& train_data,
                    const vector<vector<T>>& test_data,
                    int num_queries,
                    auto& index,
                    const string& algorithm_name) {
    
<<<<<<< HEAD
    cout << "Processing queries..." << endl;
=======
    cout << "Processing queries" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    cout << "Total queries to process: " << num_queries << endl;
    
    vector<vector<int>> approx_results, true_results, range_results;
    vector<float> afs, recalls;
    double total_approx = 0.0, total_true = 0.0;
    auto query_loop_start = chrono::high_resolution_clock::now();

    // Convert training data to double for brute force search
    vector<vector<double>> train_double;
    for (const auto& data : train_data) {
        train_double.emplace_back(data.begin(), data.end());
    }

    for (int q = 0; q < num_queries; q++) {
        // Approximate search
        auto t_approx_start = chrono::high_resolution_clock::now();
        vector<search::point_distance> approx_pd = index.n_nearest_neighbors(test_data[q]);
        auto t_approx_end = chrono::high_resolution_clock::now();
        total_approx += chrono::duration<double>(t_approx_end - t_approx_start).count();

        // Convert to vector of indices
        vector<int> approx;
        for (const auto& pd : approx_pd) {
            approx.push_back(pd.point);
        }

        // Brute force
        vector<double> query_double(test_data[q].begin(), test_data[q].end());
        auto t_truth_start = chrono::high_resolution_clock::now();
        vector<search::point_distance> truth_pd = search::nearest_neighbors(train_double, query_double, config.N, 2);
        auto t_truth_end = chrono::high_resolution_clock::now();
        total_true += chrono::duration<double>(t_truth_end - t_truth_start).count();

        vector<int> truth;
        for (const auto& pd : truth_pd) {
            truth.push_back(pd.point);
        }

        // Range search
        vector<int> range_res;
        if (config.range_enabled) {
            vector<search::point_distance> range_pd = index.range_search(test_data[q], static_cast<int>(config.R));
            for (const auto& pd : range_pd) {
                range_res.push_back(pd.point);
            }
        }

        // Compute metrics
        float af = 1.0f;
        if (!approx.empty() && !truth.empty()) {
            double d_approx = get_distance(test_data[q], train_data[approx[0]]);
            double d_true = get_distance(test_data[q], train_data[truth[0]]);
            af = compute_approximation_factor(d_approx, d_true);
        }
        float recall = compute_recall(approx, truth);

        approx_results.push_back(approx);
        true_results.push_back(truth);
        range_results.push_back(range_res);
        afs.push_back(af);
        recalls.push_back(recall);

        // Progress updates
        if ((q + 1) % 100 == 0 || q == 0) {
            auto now = chrono::high_resolution_clock::now();
            double elapsed = chrono::duration<double>(now - query_loop_start).count();
            print_progress(q + 1, num_queries, elapsed, recalls, config.N);
        }
    }

    // Write output and print results
    float qps = num_queries / total_approx;
    double t_approx_avg = total_approx / num_queries;
    double t_true_avg = total_true / num_queries;

    write_results(config.output_file, config, test_data, train_data,
                approx_results, true_results, range_results, afs, recalls,
                qps, t_approx_avg, t_true_avg);

    print_results(afs, recalls, qps, t_approx_avg, t_true_avg);
}

template<typename T>
void process_queries_lsh(const Config& config,
                        const vector<vector<T>>& train_data,
                        const vector<vector<T>>& test_data,
                        int num_queries,
                        lsh<T>& lsh_index) {
    
<<<<<<< HEAD
    cout << "Processing queries..." << endl;
=======
    cout << "Processing queries" << endl;
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    cout << "Total queries to process: " << num_queries << endl;
    
    vector<vector<int>> approx_results, true_results, range_results;
    vector<float> afs, recalls;
    double total_approx = 0.0, total_true = 0.0;
    auto query_loop_start = chrono::high_resolution_clock::now();

    for (int q = 0; q < num_queries; q++) {
        // Brute force
        auto t_truth_start = chrono::high_resolution_clock::now();
        vector<int> truth = lsh_index.brute_force_knn(test_data[q], config.N);
        auto t_truth_end = chrono::high_resolution_clock::now();
        total_true += chrono::duration<double>(t_truth_end - t_truth_start).count();

        // Approximate search
        auto t_approx_start = chrono::high_resolution_clock::now();
        vector<int> approx = lsh_index.query_knn(test_data[q], config.N);
        auto t_approx_end = chrono::high_resolution_clock::now();
        total_approx += chrono::duration<double>(t_approx_end - t_approx_start).count();

        // Range search
        vector<int> range_res;
        if (config.range_enabled) {
            range_res = lsh_index.range_search(test_data[q], config.R);
        }

        // Compute metrics
        float af = 1.0f;
        if (!approx.empty() && !truth.empty()) {
            double d_approx = get_distance(test_data[q], train_data[approx[0]]);
            double d_true = get_distance(test_data[q], train_data[truth[0]]);
            af = compute_approximation_factor(d_approx, d_true);
        }
        float recall = compute_recall(approx, truth);

        approx_results.push_back(approx);
        true_results.push_back(truth);
        range_results.push_back(range_res);
        afs.push_back(af);
        recalls.push_back(recall);

        // Progress updates
        if ((q + 1) % 100 == 0 || q == 0) {
            auto now = chrono::high_resolution_clock::now();
            double elapsed = chrono::duration<double>(now - query_loop_start).count();
            print_progress(q + 1, num_queries, elapsed, recalls, config.N);
        }
    }

    // Write output and print results
    float qps = num_queries / total_approx;
    double t_approx_avg = total_approx / num_queries;
    double t_true_avg = total_true / num_queries;

    write_results(config.output_file, config, test_data, train_data,
                approx_results, true_results, range_results, afs, recalls,
                qps, t_approx_avg, t_true_avg);

    print_results(afs, recalls, qps, t_approx_avg, t_true_avg);
<<<<<<< HEAD
}
=======
}
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
