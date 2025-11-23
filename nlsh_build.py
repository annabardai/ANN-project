import argparse
import numpy as np
import torch
from mnist_read import mnistread
from sift_read import siftread
from knn_graph import KNNGraph
from knn_graph_adjacency import knn_file_to_mutual_adjacency, save_sparse_adjacency_to_txt, get_max_node_id
from kahip_transform import adjacency_txt_to_kahip_graph, run_kahip
from train_kahip_classifier import FeedforwardClassifier, train_classifier
import os
from collections import defaultdict
import pickle


def save_inverted_file(labels, path):
    inverted = defaultdict(list)
    for i, label in enumerate(labels):
        inverted[int(label)].append(i)
    with open(path, "wb") as f:
        pickle.dump(dict(inverted), f)

def main():
    parser = argparse.ArgumentParser(description='nlsh_build: Build k-NN graph, partition, train classifier, write index.')
    parser.add_argument('-d', required=True, help='Input dataset file (e.g., input.dat)')
    parser.add_argument('-i', required=True, help='Index output prefix/path (e.g., nlsh_index)')
    parser.add_argument('-type', required=True, choices=['mnist', 'sift'])
    parser.add_argument('--knn', type=int, default=10)
    parser.add_argument('-m', type=int, default=100)
    parser.add_argument('--imbalance', type=float, default=0.03)
    parser.add_argument('--kahip_mode', type=int, default=2) # 0=FAST,1=ECO,2=STRONG
    parser.add_argument('--layers', type=int, default=3)
    parser.add_argument('--nodes', type=int, default=64)
    parser.add_argument('--epochs', type=int, default=10)
    parser.add_argument('--batch_size', type=int, default=128)
    parser.add_argument('--lr', type=float, default=0.001)
    parser.add_argument('--seed', type=int, default=1)
    args = parser.parse_args()

    np.random.seed(args.seed)
    torch.manual_seed(args.seed)

    # 1. Load data and build vectors
    vectors_npy = args.i + "_vectors.npy"
    if args.type == 'mnist':
        mnistread(args.d, args.i + "_vectors")  # saves {args.i}_vectors.npy
        X = np.load(vectors_npy)
    else:
        siftread(args.d, args.i + "_vectors")   # saves {args.i}_vectors.npy
        X = np.load(vectors_npy)
    print(f"Loaded data: {X.shape}")

    # 2. Build kNN graph
    knn_graph_file = args.i + "_knn.txt"
    knn_graph = KNNGraph(k=args.knn)
    knn_graph.build(X)
    knn_graph.save_to_file(knn_graph_file)
    n_points = len(X)

    # 3. Build mutual adjacency, as in your knn_graph_adjacency.py
    mutual_adj = knn_file_to_mutual_adjacency(knn_graph_file, n_points)
    mutual_adj_file = args.i + "_adjacency.txt"
    save_sparse_adjacency_to_txt(mutual_adj, mutual_adj_file)

    # 4. Convert to KaHIP format and run KaHIP
    kahip_graph_file = args.i + ".graph"
    adjacency_txt_to_kahip_graph(mutual_adj_file, kahip_graph_file, n_points)
    kahip_part_file = args.i + f".graph.part.{args.m}"
    mode_dict = {0: "fast", 1: "eco", 2: "strong"}
    kahip_mode = mode_dict.get(args.kahip_mode, "strong")
    run_kahip(kahip_graph_file, args.m, output_file=kahip_part_file)

    # 5. Read KaHIP labels
    labels = np.loadtxt(kahip_part_file, dtype=int)
    np.savetxt(args.i + "_labels.txt", labels, fmt='%d')

    # 6. Train classifier (MLP) to predict label from vector
    num_classes = int(labels.max()) + 1
    model = FeedforwardClassifier(input_dim=X.shape[1], num_classes=num_classes, hidden_dim=args.nodes, num_layers=args.layers)
    model = train_classifier(X, labels, num_classes, batch_size=args.batch_size, epochs=args.epochs, lr=args.lr, model=model, seed=args.seed)
    model_path = args.i + "_model.pth"
    torch.save(model.state_dict(), model_path)

    # 7. Build and save inverted file
    inverted_file_path = args.i + "_inverted.pkl"
    save_inverted_file(labels, inverted_file_path)

    print(f"Index built and saved, files:\n{vectors_npy}\n{args.i}_labels.txt\n{model_path}\n{inverted_file_path}")

if __name__ == "__main__":
    main()