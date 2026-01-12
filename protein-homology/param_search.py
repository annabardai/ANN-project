import argparse
import pickle
import time
import itertools
import numpy as np
import torch
import esm
from sklearn.preprocessing import normalize
import pandas as pd
import os

# Import all necessary components from our project
from utils import parse_fasta, run_blast, parse_blast_results, calculate_recall
from protein_embed import generate_embeddings
from ann_methods.lsh import EuclideanLSH
from ann_methods.hypercube import Hypercube
from ann_methods.ivf import IVFFlat, IVFPQ # <-- Import IVFPQ

def main():
    parser = argparse.ArgumentParser(description="Hyperparameter grid search for ANN methods.")
    parser.add_argument("-d", "--database", required=True, help="Path to the protein embeddings file (protein_vectors.dat).")
    parser.add_argument("-dbfasta", "--database_fasta", required=True, help="Path to the original database FASTA file (swissprot.fasta).")
    parser.add_argument("-q", "--queries", required=True, help="FASTA file with query proteins.")
    parser.add_argument("-o", "--output", required=True, help="Output CSV file to save detailed search results.")
    parser.add_argument("-N", type=int, default=50, help="Value of N for Recall@N evaluation.")
    parser.add_argument("--subset", type=int, default=None, help="Use a subset of the database for faster search (highly recommended). Set to 0 for full dataset.")
    args = parser.parse_args()

    # --- 1. Define the Parameter Search Space ---
    # Added IVFPQ to the grid. The embedding dimension is 320.
    # We choose m_subspaces that are divisors of 320 (e.g., 8, 16, 32).
    param_grid = {
        'EuclideanLSH': {
            'k_hash': [8, 12],
            'L_tables': [10, 20],
            'w': [0.1, 0.25, 0.5]
        },
        'Hypercube': {
            'num_bits': [12, 16],
            'probes': [1, 5]
        },
        'IVFFlat': {
            'n_clusters': [50, 100, 200],
            'n_probes': [1, 5, 10]
        },
        # --- NEW: Added search space for IVFPQ ---
        'IVFPQ': {
            'n_clusters': [100, 200],         # Coarse quantization
            'n_probes': [1, 5],               # Coarse search depth
            'm_subspaces': [8, 16, 32]        # Product quantization compression level
        }
    }

    # --- 2. Load Data and Generate Ground Truth (ONCE) ---
    print("Loading database embeddings...")
    with open(args.database, 'rb') as f:
        db_embeddings = pickle.load(f)

    db_ids = list(db_embeddings.keys())
    db_vectors_raw = np.array(list(db_embeddings.values()))

    if args.subset and args.subset > 0:
        print(f"Using a subset of {args.subset} data points for the search.")
        db_ids = db_ids[:args.subset]
        db_vectors_raw = db_vectors_raw[:args.subset]
    
    db_vectors = db_vectors_raw

    print("Loading ESM-2 model for on-the-fly query embedding...")
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    model, alphabet = esm.pretrained.esm2_t6_8M_UR50D()
    model = model.to(device); model.eval()

    print("\n--- Generating Ground Truth (BLAST) ---")
    blast_output_file = "blast_results_params.tsv"
    run_blast(args.database_fasta, args.queries, blast_output_file)
    blast_ground_truth, _ = parse_blast_results(blast_output_file)
    print("Ground truth generated.")

    print("\n--- Generating Query Embeddings ---")
    query_sequences = parse_fasta(args.queries)
    query_embeddings_raw = generate_embeddings(model, alphabet, query_sequences, device)

    # --- 3. Run the Grid Search ---
    all_run_results = []
    total_start_time = time.time()

    # --- UPDATED: Added IVFPQ to the method map ---
    method_map = {
        'EuclideanLSH': EuclideanLSH,
        'Hypercube': Hypercube,
        'IVFFlat': IVFFlat,
        'IVFPQ': IVFPQ
    }

    for method_name, grid in param_grid.items():
        print(f"\n===== Starting Search for {method_name} =====")
        
        param_names = list(grid.keys())
        param_combinations = list(itertools.product(*grid.values()))

        for combo in param_combinations:
            params = dict(zip(param_names, combo))
            
            # --- For each parameter combination, run a full benchmark ---
            total_recall = 0
            num_queries = len(query_embeddings_raw)
            query_times = []

            try:
                print(f"Testing params: {params}")
                
                # --- NEW: Handle the fixed n_bits_per_subspace for IVFPQ ---
                build_params = params.copy()
                if method_name == 'IVFPQ':
                    build_params['n_bits_per_subspace'] = 8

                # 1. Build index
                build_start = time.time()
                method_instance = method_map[method_name](db_vectors, db_ids, **build_params)
                method_instance.fit()
                build_time = time.time() - build_start
                print(f"Index built in {build_time:.2f}s")

                # 2. Run queries
                for query_id, query_vector_raw in query_embeddings_raw.items():
                    query_vector = normalize(query_vector_raw.reshape(1, -1), axis=1)[0]
                    
                    blast_top_n_ids = {res['id'] for res in blast_ground_truth.get(query_id, [])[:args.N]}
                    if not blast_top_n_ids: continue

                    query_start = time.time()
                    neighbor_ids, _ = method_instance.query(query_vector, args.N)
                    query_times.append(time.time() - query_start)

                    total_recall += calculate_recall(neighbor_ids, blast_top_n_ids)
                
                # 3. Aggregate results
                avg_query_time = np.mean(query_times) if query_times else 0
                avg_qps = 1 / avg_query_time if avg_query_time > 0 else float('inf')
                avg_recall = total_recall / num_queries

                print(f"Result: Avg Recall = {avg_recall:.4f}, Avg QPS = {avg_qps:.2f}")

                all_run_results.append({
                    'method': method_name,
                    'params': str(params),
                    'recall': avg_recall,
                    'qps': avg_qps,
                    'build_time': build_time
                })

            except Exception as e:
                print(f"!!! ERROR testing {method_name} with params {params}: {e}")
                continue
    
    # --- 4. Analyze and Report Results ---
    if not all_run_results:
        print("No results to report. The search may have failed.")
        if os.path.exists(blast_output_file): os.remove(blast_output_file)
        return

    df = pd.DataFrame(all_run_results)
    df['balance_score'] = df['recall'] * np.log10(df['qps'].replace(0, 1)) # Use log for balance

    print(f"\n\n===== Grid Search Complete ({time.time() - total_start_time:.2f}s) =====")
    print("\n--- Optimal Parameter Findings ---")

    for method_name in param_grid.keys():
        method_df = df[df['method'] == method_name]
        if method_df.empty:
            print(f"\n--- {method_name} ---")
            print("No successful runs for this method.")
            continue

        best_recall_row = method_df.loc[method_df['recall'].idxmax()]
        best_qps_row = method_df.loc[method_df['qps'].idxmax()]
        best_balance_row = method_df.loc[method_df['balance_score'].idxmax()]

        print(f"\n--- {method_name} ---")
        print(f"🚀 Best Speed      : Params={best_qps_row['params']}, QPS={best_qps_row['qps']:.2f}, Recall={best_qps_row['recall']:.4f}")
        print(f"🎯 Best Recall     : Params={best_recall_row['params']}, QPS={best_recall_row['qps']:.2f}, Recall={best_recall_row['recall']:.4f}")
        print(f"⚖️  Best Balance    : Params={best_balance_row['params']}, QPS={best_balance_row['qps']:.2f}, Recall={best_balance_row['recall']:.4f}")

    # Save detailed results to CSV
    df.to_csv(args.output, index=False)
    print(f"\nDetailed results from all runs have been saved to '{args.output}'")
    if os.path.exists(blast_output_file): os.remove(blast_output_file)


if __name__ == "__main__":
    main()