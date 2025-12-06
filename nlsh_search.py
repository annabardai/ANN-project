import torch
import torch.nn.functional as F
import numpy as np
import argparse
import os
import time
import pickle

def load_vectors_from_file(datafile, dset_type, output_npy=None):
    #decoding raw dataset files (mnist/sift) into vectors
    if dset_type == "mnist":
        from mnist_read import mnistread
        mnist = mnistread(datafile, output_npy.rstrip(".npy") if output_npy else "tmp_vectors")
        vectors_k = np.array([[px / 255.0 for px in img] for img in mnist.images], dtype=np.float32)
        if output_npy:
            np.save(output_npy, vectors_k)
        return vectors_k
    elif dset_type == "sift":
        from sift_read import siftread
        sift = siftread(datafile, output_npy.rstrip(".npy") if output_npy else "tmp_vectors")
        vectors_k = np.array(sift.vectors, dtype=np.float32)
        if output_npy:
            np.save(output_npy, vectors_k)
        return vectors_k
    else:
        #wrong dataset type
        raise ValueError("Unknown dataset type: " + dset_type)

def load_labels(index_prefix):
    #reading one label per vector(partition labels from KaHIP)
    labels_path = index_prefix + "_labels.txt"
    with open(labels_path) as f:
        return np.array([int(line.strip()) for line in f if line.strip()], dtype=np.int64)

def build_inverted_file(index_prefix):
    # inverted file as label
    with open(index_prefix + "_inverted.pkl", "rb") as f:
        return pickle.load(f)

def load_model(index_prefix, input_dim, num_bins, nodes=64, layers=3): #loading trained classifier model
    model_path = index_prefix + "_model.pth"
    from train_kahip_classifier import FeedforwardClassifier
    model = FeedforwardClassifier(input_dim, num_bins, hidden_dim=nodes, num_layers=layers)
    model.load_state_dict(torch.load(model_path, map_location="cpu"))
    model.eval() # disable gradients
    return model

def get_candidates_from_top_bins(probs, T, inverted_file):
    top_bins = probs.argsort()[-T:][::-1] #top T most probable partitions predicted by the model
    candidates = []
    for b in top_bins:
        candidates.extend(inverted_file.get(b, []))
    return candidates

def exhaustive_search(query, database, candidate_idxs, topN):
    if not candidate_idxs:
        return [], [] # no candidates found
    candidates = database[candidate_idxs]
    dists = np.linalg.norm(candidates - query, axis=1) #we only compute distances inside selected partitions
    idxs = np.argsort(dists)[:topN] #top N nearest neighbors 
    return [candidate_idxs[i] for i in idxs], dists[idxs]

def true_exhaustive_nn(query, database, N, R=None): # brute-force search for true nearest neighbors
    dists = np.linalg.norm(database - query, axis=1)
    sorted_idx = np.argsort(dists)
    nn_idx = sorted_idx[:N] # true top N nearest neighbors
    #true R-range neighbors 
    if R is not None:
        r_near = sorted_idx[dists[sorted_idx] <= R]
    else:
        r_near = []
    return nn_idx, dists[nn_idx], r_near

def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument('-d', required=True, help='Full dataset')
    parser.add_argument('-q', required=True, help='query dataset')
    parser.add_argument('-i', required=True, help='index file')
    parser.add_argument('-o', required=True, help='output file')
    parser.add_argument('-type', required=True, choices=['mnist', 'sift'])
    parser.add_argument('-N', type=int, default=1)
    parser.add_argument('-R', type=float, default=None)
    parser.add_argument('-T', type=int, default=5)
    parser.add_argument('-range', type=str, choices=['true', 'false'], default='true')
    parser.add_argument('--nodes', type=int, default=64)
    parser.add_argument('--layers', type=int, default=3)
    return parser.parse_args()

def main():
    args = parse_args()
    dset_type = args.type
    outRadius = args.R # default radius if not provided
    if outRadius is None:
        outRadius = 2000 if dset_type == "mnist" else 2800

    range_search = args.range.lower() == 'true'

    #storing database and query vectors
    db_npy = args.i + "_vectors.npy" #database vectors npy
    Q_npy = "tmp_qvecs.npy" #query vectors npy

    #load database vectors
    if not os.path.exists(db_npy):
        db_vectors = load_vectors_from_file(args.d, dset_type, db_npy)
    else:
        db_vectors = np.load(db_npy)
    #load query vectors
    if args.q.endswith(".npy") and os.path.exists(args.q):
        queries = np.load(args.q)
    else:
        queries = load_vectors_from_file(args.q, dset_type, Q_npy)

    #load kaHIP partition labels, inverted file and trained model
    labels = load_labels(args.i) #load KaHIP partition labels
    num_bins = int(labels.max()) + 1 #number of bins/partitions
    inverted_file = build_inverted_file(args.i) #build inverted index
    model = load_model(args.i, db_vectors.shape[1], num_bins, nodes=args.nodes, layers=args.layers) #load trained classifier model

    METHOD_NAME = "Neural LSH"
    N = args.N
    R = outRadius
    Q = len(queries)

    #initializing metrics
    sum_AF = 0.0
    count_AF = 0
    sum_recall = 0.0
    sum_tApprox = 0.0
    sum_tTrue = 0.0
    
    start_all = time.time()
    with open(args.o, "w") as fout:
        for qi, q in enumerate(queries):
            q_id = qi            
            t0 = time.time()
            q_tensor = torch.from_numpy(q).unsqueeze(0)
            with torch.no_grad():
                logits = model(q_tensor)
                probs = F.softmax(logits, dim=1).cpu().numpy().squeeze() #calculate approximate neighbors nLSH
            candidate_idxs = get_candidates_from_top_bins(probs, args.T, inverted_file)
            idxs, approx_dists = exhaustive_search(q, db_vectors, candidate_idxs, N)
            tApprox = time.time() - t0

            
            t1 = time.time()
            true_idxs, true_dists, r_near = true_exhaustive_nn(q, db_vectors, N, R) # brute-force search
            tTrue = time.time() - t1

            
            eps = 1e-6  # avoid dividing by tiny true distances
            if len(approx_dists) == N and len(true_dists) == N:
                # mask out extremely small true distances (likely self-matches)
                valid_mask = true_dists > eps
                if valid_mask.sum() > 0:
                    af = np.mean(approx_dists[valid_mask] / (true_dists[valid_mask] + eps))
                else:
                    # fallback: compare means (less sensitive to zeros)
                    af = (np.mean(approx_dists) / (np.mean(true_dists) + eps))
            else:
                af = np.nan  # skip queries without full results
             #calculate approximation factor
            recall = len(set(idxs) & set(true_idxs)) / N if N > 0 else 0.0 #calculate recall

            sum_AF += 0 if np.isnan(af) else af
            count_AF += 0 if np.isnan(af) else 1
            sum_recall += recall
            sum_tApprox += tApprox #cumulative approximate search time
            sum_tTrue += tTrue #cumulative true search time

            #query output written on file
            fout.write(f"{METHOD_NAME}\n")
            fout.write(f"Query: {q_id}\n")
            for i, db_idx in enumerate(idxs):
                fout.write(f"Nearest neighbor-{i+1}: {db_idx}\n")
                fout.write(f"distanceApproximate: {approx_dists[i]:.8f}\n")
                distance_true = float(np.linalg.norm(db_vectors[db_idx] - q))
                fout.write(f"distanceTrue: {distance_true:.8f}\n")
            fout.write(f"R-near neighbors:\n")
            for db_idx in r_near:
               fout.write(f"{db_idx}\n")

    avg_AF = (sum_AF / count_AF) if count_AF > 0 else float('nan')
    end_all = time.time()
    QPS = Q / (end_all - start_all)
    with open(args.o, "a") as fout:
        fout.write(f"Average AF: {avg_AF:.8f}\n")
        print(f"Average AF: {avg_AF:.8f}\n")
        fout.write(f"Recall@N: {sum_recall/Q:.8f}\n")
        print(f"Recall@N: {sum_recall/Q:.8f}\n")
        fout.write(f"QPS: {QPS:.8f}\n")
        print(f"QPS: {QPS:.8f}\n")
        fout.write(f"tApproximateAverage: {sum_tApprox/Q:.8f}\n")
        print(f"tApproximateAverage: {sum_tApprox/Q:.8f}\n")
        fout.write(f"tTrueAverage: {sum_tTrue/Q:.8f}\n")
        print(f"tTrueAverage: {sum_tTrue/Q:.8f}\n")

    print(f"Wrote search results to {args.o}")

if __name__ == '__main__':
    main()