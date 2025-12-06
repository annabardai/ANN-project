import argparse
import numpy as np
import torch
from mnist_read import mnistread
from sift_read import siftread
from knn_graph import KNNGraph
from knn_graph_adjacency import knn_file_to_mutual_adjacency_graph, save_sparse_adjacency_to_txt, get_max_node_id
from kahip_transform import adjacency_to_kahip_graph, run_kahip
from train_kahip_classifier import FeedforwardClassifier, train_classifier
import os
from collections import defaultdict
import pickle


def save_inverted_index(labels, path): #saving inverted vector index
    inverted = defaultdict(list)
    for i, label in enumerate(labels):
        inverted[int(label)].append(i)
    with open(path, "wb") as f:
        pickle.dump(dict(inverted), f)

def main(): #pipline to build nlsh index
    parser = argparse.ArgumentParser(description='nlsh_build: build k-NN graph, partition, train classifier and create index.')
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
    parser.add_argument('--subset', type=int, default=None, help='If set, use only this many samples from the start of the dataset')
    args = parser.parse_args()

    # Set random seeds for reproducibility
    np.random.seed(args.seed)
    torch.manual_seed(args.seed)

    
    vectors_npy = args.i + "_vectors.npy" #output file for vectors
    # loading data and building vectors
    if args.type == 'mnist':
        mnistread(args.d, args.i + "_vectors")  # saves {args.i}_vectors.npy
        npvectors = np.load(vectors_npy)
    elif args.type == 'sift':
        siftread(args.d, args.i + "_vectors")   # saves {args.i}_vectors.npy
        npvectors = np.load(vectors_npy)
    else:
        print(f"error: wrong 'type' argument\n")
        
    #print(f"loaded data: {npvectors.shape}") #used for testing only
    
    if args.subset is not None:
        print(f"using only a subset of {args.subset} points")
        npvectors = npvectors[:args.subset]
    else:
        print(f"using the entire dataset")
    
    knn_graph_file = args.i + "_knn.txt" #building knn graph
    knn_graph = KNNGraph(k=args.knn) # k-nearest neighbors per point
    knn_graph.build(npvectors) # build knn using sklearn
    knn_graph.save_to_file(knn_graph_file)
    n_points = len(npvectors)

    
    mutual_adj = knn_file_to_mutual_adjacency_graph(knn_graph_file, n_points) #building mutual adjacency graph(each directed edge weighs 1, mutual edges weigh 2)
    mutual_adj_file = args.i + "_adjacency.txt"
    save_sparse_adjacency_to_txt(mutual_adj, mutual_adj_file)

    kahip_graph_file = args.i + ".graph"
    adjacency_to_kahip_graph(mutual_adj_file, kahip_graph_file, n_points) # converting to kahip format,
    kahip_part_file = args.i + f".graph.part.{args.m}"
    mode_dict = {0: "fast", 1: "eco", 2: "strong"}
    kahip_mode = mode_dict.get(args.kahip_mode, "strong") #default to strong( mode affects speed vs quality of partitioning)
    run_kahip(kahip_graph_file, args.m, output_filename=kahip_part_file, imbalance=args.imbalance) #kahip execution

    
    labels = np.loadtxt(kahip_part_file, dtype=int) #reading KaHIP labels
    np.savetxt(args.i + "_labels.txt", labels, fmt='%d')


    # train mlp classifier to predict the label from the given vector
    num_classes = int(labels.max()) + 1
    model = FeedforwardClassifier(input_dim=npvectors.shape[1], num_classes=num_classes, hidden_dim=args.nodes, num_layers=args.layers)
    model = train_classifier(npvectors, labels, num_classes, batch_size=args.batch_size, epochs=args.epochs, lr=args.lr, model=model, seed=args.seed) #training using pytorch
    # saving the trained model
    model_path = args.i + "_model.pth"
    torch.save(model.state_dict(), model_path)

    inverted_file_path = args.i + "_inverted.pkl"
    save_inverted_index(labels, inverted_file_path) #saving index

    # Final output message
    print(f"Index built and saved, files:\n{vectors_npy}\n{args.i}_labels.txt\n{model_path}\n{inverted_file_path}")

if __name__ == "__main__":
    main()