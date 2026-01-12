import subprocess
import os

def run_kahip(graph_file, num_parts, kahip_bin, imbalance=0.03):
    #runs KaHIP to partition the graph
    output_filename = f"{graph_file}.part.{num_parts}"

    kahip_path = os.path.expanduser(kahip_bin)

    if not os.path.exists(kahip_path):
        raise FileNotFoundError(f"KaHIP executable not found at '{kahip_path}'. Please check the path.")

    cmd = [
        kahip_path,
        graph_file,
        f"--k={num_parts}",
        "--preconfiguration=strong",
        f"--imbalance={imbalance}",
        f"--output_filename={output_filename}"
    ]
    print(f"Running KaHIP: {' '.join(cmd)}")
    try:
        subprocess.run(cmd, check=True, capture_output=True, text=True)
    except (subprocess.CalledProcessError, FileNotFoundError) as e:
        print("KaHIP execution failed!")
        if hasattr(e, 'stderr'):
            print(f"Stderr: {e.stderr}")
        raise e

    if not os.path.isfile(output_filename):
        raise RuntimeError(f"KaHIP output partition file not produced: {output_filename}")
    return output_filename

def adjacency_to_kahip_graph(input_file, output_file, num_nodes):
    #converts an edge list to KaHIP adjacency list format
    adj = [[] for _ in range(num_nodes)]
    with open(input_file) as f:
        for line in f:
            i, j, _ = map(int, line.split())
            if i < num_nodes and j < num_nodes:
                adj[i].append(j)
                adj[j].append(i)

    edge_count = 0
    with open(output_file, "w") as f:
        #counting edges for the header
        for i in range(num_nodes):
            unique_neighbors = sorted(list(set(adj[i])))
            adj[i] = [n for n in unique_neighbors if n != i]
            edge_count += len(adj[i])
        
        f.write(f"{num_nodes} {edge_count // 2}\n")
        
        #creates the graph
        for i in range(num_nodes):
            line = " ".join(str(n + 1) for n in adj[i]) # KaHIP is 1-indexed
            f.write(line + "\n")