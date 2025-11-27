import subprocess

def run_kahip(graph_file, num_parts, output_filename=None, imbalance=0.03):
    import os

    if not output_filename:
        output_filename = f"{graph_file}.part.{num_parts}" #default output filename
    
    kahip_bin = "./KaHIP/build/kaffpa"  # location of the kahip c++ executable
    
    cmd = [
        kahip_bin,
        graph_file,
        f"--k={num_parts}",
        "--preconfiguration=fast",
        f"--imbalance={imbalance}",
        f"--output_filename={output_filename}"
    ]
    print(f"running: {' '.join(cmd)}")
    result = subprocess.run(cmd, check=True, capture_output=True, text=True)

    print(result.stdout)
    print(result.stderr)
    if not os.path.isfile(output_filename):
        raise RuntimeError(f"output part file {output_filename} not produced!")
    return output_filename



def adjacency_to_kahip_graph(input_file, output_file, num_nodes):
    
    adj = [[] for _ in range(num_nodes)]
    with open(input_file) as f: # build adjacency list
        for line in f:
            i, j, val = map(int, line.split())
            adj[i].append(j)
            adj[j].append(i)  # undirected

    for neigh in adj: 
    
        visited = set()
        new_neigh = []
        for n in neigh:
            if n not in visited and n != neigh:
                visited.add(n)
                new_neigh.append(n) 
        neigh[:] = new_neigh #removing duplicates and self loops

    edge_count = sum(len(neigh) for neigh in adj) // 2  # undirected edges
    with open(output_file, "w") as f:
        f.write(f"{num_nodes} {edge_count}\n")
        for neigh in adj:
            line = " ".join(str(n+1) for n in sorted(neigh))
            f.write(line + "\n")