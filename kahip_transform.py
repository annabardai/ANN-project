import subprocess

def run_kahip(graph_file, num_parts, output_file=None):
    import os

    if not output_file:
        output_file = f"{graph_file}.part.{num_parts}"
    # Set the KaHIP executable path if not in $PATH
    kahip_bin = "./KaHIP/build/kaffpa"  # edit path if necessary
    
    cmd = [
        "./KaHIP/build/kaffpa",
        graph_file,
        f"--k={num_parts}",
        "--preconfiguration=fast",   # or 'eco', or 'strong'
        f"--output_filename={output_file}"
    ]
    print(f"Running: {' '.join(cmd)}")
    result = subprocess.run(cmd, check=True, capture_output=True, text=True)

    print(result.stdout)
    print(result.stderr)
    if not os.path.isfile(output_file):
        raise RuntimeError(f"Output part file {output_file} not produced!")
    return output_file



def adjacency_txt_to_kahip_graph(input_file, output_file, num_nodes):
    # Build adjacency list
    adj = [[] for _ in range(num_nodes)]
    with open(input_file) as f:
        for line in f:
            i, j, val = map(int, line.split())
            adj[i].append(j)
            adj[j].append(i)  # undirected

    # Remove duplicates and self loops
    for neigh in adj:
        seen = set()
        new_neigh = []
        for n in neigh:
            if n not in seen and n != neigh:
                seen.add(n)
                new_neigh.append(n)
        neigh[:] = new_neigh

    edge_count = sum(len(neigh) for neigh in adj) // 2  # undirected edges
    with open(output_file, "w") as f:
        f.write(f"{num_nodes} {edge_count}\n")
        for neigh in adj:
            # KaHIP needs 1-based node numbers
            line = " ".join(str(n+1) for n in sorted(neigh))
            f.write(line + "\n")