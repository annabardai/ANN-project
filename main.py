from mnist_read import *
from sift_read import *
from knn_graph import *
from knn_graph_adjacency import *
from kahip_transform import *   
import argparse
import os

n_points = 0
def create_mnist_knn_graph(mnist_file: str, k: int = 10, approximate: bool = False):
    """Create kNN graph from MNIST data"""
    print("Reading MNIST data...")
    mnist_data = mnistread(mnist_file)
    
    if not mnist_data.images:
        print("Failed to load MNIST data")
        return
    
    print(f"Loaded {len(mnist_data.images)} MNIST images")
    
    # Convert images to vectors (normalize pixel values to [0, 1])
    vectors = []
    for image in mnist_data.images:
        normalized_image = [pixel / 255.0 for pixel in image]
        vectors.append(normalized_image)
    
    # Build kNN graph
    knn_graph = KNNGraph(k=k)

    knn_graph.build(vectors)
    
    # Save graph
    output_file = f"mnist_knn_k.txt"
    knn_graph.save_to_file(output_file)
    
    # Display some statistics
    print("\n=== MNIST kNN Graph Statistics ===")
    print(f"Number of nodes: {len(knn_graph.graph)}")
    print(f"k value: {knn_graph.k}")
    n_points =len(knn_graph.graph)
    # Show neighbors for first few points
    for i in range(min(3, len(vectors))):
        neighbors = knn_graph.get_neighbors(i)
        print(f"Point {i} neighbors: {[n[0] for n in neighbors[:5]]}...")

def create_sift_knn_graph(sift_file: str, k: int = 10):
    """Create kNN graph from SIFT data"""
    print("Reading SIFT data...")
    sift_data = siftread(sift_file)
    
    if not sift_data.vectors:
        print("Failed to load SIFT data")
        return
    
    print(f"Loaded {len(sift_data.vectors)} SIFT vectors")
    print(f"SIFT dimension: {sift_data.dimension}")
    
    # Build kNN graph
    knn_graph = KNNGraph(k=k)
    
   
    knn_graph.build(sift_data.vectors)
    
    # Save graph
    output_file = f"sift_knn_k.txt"
    knn_graph.save_to_file(output_file)
    
    # Display some statistics
    print("\n=== SIFT kNN Graph Statistics ===")
    print(f"Number of nodes: {len(knn_graph.graph)}")
    print(f"k value: {knn_graph.k}")
    n_points =len(knn_graph.graph)
    # Show neighbors for first few points
    for i in range(min(3, len(sift_data.vectors))):
        neighbors = knn_graph.get_neighbors(i)
        print(f"Point {i} neighbors: {[n[0] for n in neighbors[:5]]}...")

def main():
    parser = argparse.ArgumentParser(description='Build kNN graphs from MNIST or SIFT data')
    parser.add_argument('--dataset', type=str, required=True, choices=['mnist', 'sift'],
                       help='Dataset to use: mnist or sift')
    parser.add_argument('--file', type=str, required=True,
                       help='Path to the dataset file')
    parser.add_argument('--k', type=int, default=10,
                       help='Number of nearest neighbors (default: 10)')

    
    args = parser.parse_args()
    
    if args.dataset == 'mnist':
        #create_mnist_knn_graph(args.file, args.k)
        n_points = get_max_node_id("mnist_knn_k.txt")  # this must print 60000
        #mnist_matrix = knn_file_to_mutual_adjacency("mnist_knn_k.txt", n_points)
        #save_sparse_adjacency_to_txt(mnist_matrix, "mnist_knn_adjacency.txt")
        adjacency_txt_to_kahip_graph("mnist_knn_adjacency.txt", "mnist_knn.graph", n_points)
        out = run_kahip("mnist_knn.graph", 8, output_file="mnist_knn.graph.part.8")
    elif args.dataset == 'sift':
        create_sift_knn_graph(args.file, args.k)
        n_points = get_max_node_id("sift_knn_k.txt")  # this must print 60000
        sift_matrix = knn_file_to_mutual_adjacency("sift_knn_k.txt", n_points)
        save_sparse_adjacency_to_txt(sift_matrix, "sift_knn_adjacency.txt")
        adjacency_txt_to_kahip_graph("sift_knn_adjacency.txt", "sift_knn.graph", n_points)
        out = run_kahip("sift_knn.graph", 8, output_file="sift_knn.graph.part.8")
        

    
if __name__ == "__main__":
    main()