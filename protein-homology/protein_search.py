import argparse
import pickle
import time
import os
import numpy as np
import torch
import esm
from sklearn.preprocessing import normalize
from utils import parse_fasta, format_output_for_cosine, run_blast, parse_blast_results, calculate_recall
from protein_embed import generate_embeddings
from ann_methods.lsh import EuclideanLSH
from ann_methods.hypercube import Hypercube
from ann_methods.ivf import IVFFlat, IVFPQ
from ann_methods.neural_lsh import NeuralLSH

def main():
    # ... (The main function is completely unchanged)
    parser = argparse.ArgumentParser(description="Benchmark ANN methods for protein search.")
    # ... arguments ...
    parser.add_argument("-d", "--database", required=True, help="path to embeddings file.")
    parser.add_argument("-dbfasta", "--database_fasta", required=True, help="path to original fasta database.")
    parser.add_argument("-q", "--queries", required=True, help="fasta file with query proteins.")
    parser.add_argument("-o", "--output", required=True, help="output file for results.")
    parser.add_argument("-method", choices=['all', 'lsh', 'hypercube', 'ivfflat', 'ivfpq', 'neural'], default='all')
    parser.add_argument("-N", type=int, default=50, help="N for Recall@N.")
    parser.add_argument("-k", type=int, default=10, help="neighbors to show in detailed output.")
    parser.add_argument("--subset", type=int, default=None, help="use a subset instead of the entire dataset.")
    parser.add_argument("--kahip_path", default="./KaHIP/build/kaffpa", help="path to the compiled KaHIP 'kaffpa' executable.")
    args = parser.parse_args()

    print("Loading database embeddings...")
    with open(args.database, 'rb') as f: db_embeddings = pickle.load(f)
    db_ids = list(db_embeddings.keys())
    db_vectors_raw = np.array(list(db_embeddings.values()))
    if args.subset:
        print(f"using a subset of {args.subset} data points.")
        db_ids, db_vectors_raw = db_ids[:args.subset], db_vectors_raw[:args.subset]
    db_vectors = db_vectors_raw
    print("loading ESM-2 model...")
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    model, alphabet = esm.pretrained.esm2_t6_8M_UR50D()
    model = model.to(device); model.eval()

    print("\n---Generating Ground Truth (BLAST)---")
    blast_output_file = "blast_results.tsv"
    # Using the imported run_blast
    start_blast_time = time.time()
    run_blast(args.database_fasta, args.queries, blast_output_file)
    total_blast_time = time.time() - start_blast_time #calculating time elapsed for BLAST+
    blast_ground_truth, blast_identities = parse_blast_results(blast_output_file)
    print(f"BLAST search completed in {total_blast_time:.2f} seconds.")

    print("\n---Initializing ANN Methods---")
    methods, method_build_times = {}, {}
    def init_method(name, cls, **kwargs):
        if args.method == 'all' or args.method.lower() == name.lower(): #run either all or the specific method
            print(f"Initializing {cls.__name__}...")
            build_start = time.time()
            methods[cls.__name__] = cls(db_vectors, db_ids, **kwargs) #dictionary containing instances of the classes of the ann methods used
            methods[cls.__name__].fit()
            method_build_times[cls.__name__] = time.time() - build_start
            print(f"Built {cls.__name__} index in {method_build_times[cls.__name__]:.2f}s.")

    #execution parameters for each method
    init_method('lsh', EuclideanLSH, k_hash=8, L_tables=10, w=0.5)
    init_method('hypercube', Hypercube, num_bits=16, probes=5)
    init_method('ivfflat', IVFFlat, n_clusters=50, n_probes=5)
    init_method('ivfpq', IVFPQ, n_clusters=200, n_probes=5, m_subspaces=16, n_bits_per_subspace=8)
    init_method('neural', NeuralLSH, 
                kahip_path=args.kahip_path, knn=20, num_partitions=100, probes=5, 
                epochs=10, hidden_dim=128, num_layers=3)

    print("\n--- Running Benchmark ---")
    query_sequences = parse_fasta(args.queries) #loads queries as a dictionary of sequences
    query_embeddings_raw = generate_embeddings(model, alphabet, query_sequences, device) #generate query embeddings
    all_results_text = []
    for query_id, query_vector_raw in query_embeddings_raw.items():
        print(f"\nProcessing query: {query_id}")
        query_vector_normalized = normalize(query_vector_raw.reshape(1, -1), axis=1)[0]
        blast_top_n_ids = {res['id'] for res in blast_ground_truth.get(query_id, [])[:args.N]} #get the top n neighbors based on blast+ (sequence match)
        method_results = {}
        for name, method in methods.items():
            start_query = time.time()
            neighbor_ids, neighbor_dists = method.query(query_vector_normalized, args.N)
            qps = 1 / (time.time() - start_query) if (time.time() - start_query) > 0 else float('inf')
            recall = calculate_recall(neighbor_ids, blast_top_n_ids) #calculate method recall comparing the current method's top n neighbors and the match with the top n from blast+
            #ratio of blast+ neighbors in the top-n list of the current method
            details = []
            for i in range(min(args.k, len(neighbor_ids))): #protection from index error: min of k argument and the no of neighbors actually found in the method (max no: argument N)
                cosine_dist = (neighbor_dists[i]**2) / 2 #calculates cosine distance on L2(eucleidean)-normalized vectors
                details.append({'id': neighbor_ids[i], 'dist': cosine_dist, 'blast_identity': blast_identities.get(f"{query_id}-{neighbor_ids[i]}"), 'in_blast_top_n': neighbor_ids[i] in blast_top_n_ids})
            method_results[name] = {'qps': qps, 'recall': recall, 'details': details}
        method_results['BLAST'] = {'qps': len(query_sequences) / total_blast_time if total_blast_time > 0 else 0, 'recall': 1.0}
        all_results_text.append(format_output_for_cosine(query_id, args.N, method_results, args.k)) #compare distance results with blast results to make assessment for protein homology
        
    print(f"\nWriting results to {args.output}...")
    with open(args.output, 'w') as f:
        f.write("\n\n".join(all_results_text))
        f.write("\n\n--- Appendix: Index Build Times ---\n")
        for name, build_time in method_build_times.items():
            f.write(f"{name}: {build_time:.2f} seconds\n")
    print("Benchmark complete.")
    if os.path.exists(blast_output_file): os.remove(blast_output_file)

if __name__ == "__main__":
    main()