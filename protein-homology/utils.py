import subprocess
import os
from Bio import SeqIO

def run_blast(db_fasta, query_fasta, blast_output_file): #runs BLAST+ to match query elements and dataset elements
    db_name = "blast_db"     
    print("Creating BLAST database...")
    makeblastdb_cmd = [ #command line arguments for makeblastdb
        "makeblastdb",
        "-in", db_fasta,
        "-dbtype", "prot",
        "-out", db_name
    ]
    subprocess.run(makeblastdb_cmd, check=True, capture_output=True)  # create BLAST database

    
    print("Running BLASTp search...")
    blastp_cmd = [ #command line arguments for blast+
        "blastp",
        "-db", db_name,
        "-query", query_fasta,
        "-outfmt", "6 qseqid sseqid pident evalue bitscore",
        "-out", blast_output_file
    ]
    subprocess.run(blastp_cmd, check=True, capture_output=True) # run BLASTp search
    
    
    for ext in ['.phr', '.pin', '.psq']:
        if os.path.exists(db_name + ext):
            os.remove(db_name + ext) # cleaning up blast db files

def parse_blast_results(blast_output_file, e_value_threshold=1e-3):
    #Parses BLAST output and returns a dictionary of ground truth neighbors
    blast_results = {} #neighbors found in the dataset for each query
    blast_identities = {} #percentage match between query and element in the dataset
    with open(blast_output_file, 'r') as f:
        for line in f:
            parts = line.strip().split('\t') #remove whitespaces, separate by tab character
            if len(parts) < 5: continue #check if line is not empty, otherwise skip it
            query_id, subject_id, pident, evalue, bitscore = parts #list unpacking
            
            if float(evalue) > e_value_threshold: #filter out statistically insignificant matches (lower e_value->more statistically significant)
                continue
                
            if query_id not in blast_results:
                blast_results[query_id] = []
            
            blast_results[query_id].append({
                'id': subject_id,
                'identity': float(pident),
                'bitscore': float(bitscore)
            })
            
            blast_identities[f"{query_id}-{subject_id}"] = float(pident)

    for qid in blast_results:
        blast_results[qid].sort(key=lambda x: x['bitscore'], reverse=True)
        
    return blast_results, blast_identities

def calculate_recall(ann_neighbors, blast_neighbors_set): 
    #calculates recall
    if not ann_neighbors or not blast_neighbors_set:
        return 0.0
    
    no_of_ann_matches = len(set(ann_neighbors).intersection(blast_neighbors_set))
    return no_of_ann_matches / len(blast_neighbors_set)

def parse_fasta(filepath, limit=None):
    #parses a FASTA file and returns a dictionary of sequences
    sequences = {}
    with open(filepath, 'r') as handle:
        for i, record in enumerate(SeqIO.parse(handle, "fasta")):
            if limit and i >= limit: #if subset is defined
                break
            sequences[record.id] = str(record.seq)
    return sequences

def format_output_for_cosine(query_id, N_eval, method_results, top_n_details): #compares blast results with distance results and returns the output
    #formats the results for a single query into the required string format.
    output = []
    output.append(f"Query Protein: {query_id}")
    output.append(f"N = {N_eval} (size of Top-N list for Recall@N evaluation)")
    output.append("\n[1] Method Comparison Summary")
    output.append("----------------------------------------------------------------------")
    output.append(f"{'Method':<15} | {'Time/query (s)':>15} | {'QPS':>7} | {'Recall@N':>20}")
    output.append("----------------------------------------------------------------------")
    
    sorted_methods = sorted(method_results.keys(), key=lambda m: method_results[m]['qps'], reverse=True)
    
    for method_name in sorted_methods:
        if method_name == 'BLAST': continue
        stats = method_results[method_name]
        time_per_query = 1 / stats['qps'] if stats['qps'] > 0 else float('inf')
        output.append(f"{method_name:<15} | {time_per_query:>15.4f} | {stats['qps']:>7.1f} | {stats['recall'] * 100:>19.2f}%")

    blast_stats = method_results.get('BLAST', {'qps': 0, 'recall': 1.0})
    blast_time = 1 / blast_stats['qps'] if blast_stats['qps'] > 0 else float('inf')
    output.append(f"{'BLAST (Reference)':<15} | {blast_time:>15.4f} | {blast_stats['qps']:>7.1f} | {blast_stats['recall'] * 100:>19.2f}%")
    output.append("----------------------------------------------------------------------\n")

    output.append(f"[2] Top-{top_n_details} Neighbors per Method")
    for method_name in sorted_methods:
        if method_name == "BLAST": continue
        details = method_results[method_name].get('details', [])
        output.append(f"\nMethod: {method_name}")
        output.append("---------------------------------------------------------------------------------------------------")
        output.append(f"{'Rank':<5} | {'Neighbor ID':<20} | {'Cosine Dist':>12} | {'BLAST Identity':>15} | {'In BLAST Top-N?':>16} | {'Bio Comment'}")
        output.append("---------------------------------------------------------------------------------------------------")
        if not details:
            output.append("No results found.")
        for rank, detail in enumerate(details, 1):
            dist_str = f"{detail['dist']:.4f}" if detail['dist'] is not None else "N/A"
            blast_id_str = f"{detail['blast_identity']:.1f}%" if detail['blast_identity'] is not None else "N/A"
            in_blast_str = "Yes" if detail['in_blast_top_n'] else "No"
            
            bio_comment = "--"
            if detail['in_blast_top_n'] and detail['blast_identity'] is not None and detail['blast_identity'] < 30.0:
                bio_comment = "Remote homolog candidate"
            elif not detail['in_blast_top_n'] and detail['dist'] is not None and detail['dist'] < 0.2:
                 bio_comment = "False positive" #while not detected as a top-n neighbor by blast (not enough aminoacid sequence similarity) - still has a geometric similarity
            elif detail['in_blast_top_n'] and detail['blast_identity'] is not None and detail['blast_identity'] > 30.0:
                bio_comment = "Confirmed close homolog"
            output.append(f"{rank:<5} | {detail['id']:<20} | {dist_str:>12} | {blast_id_str:>15} | {in_blast_str:>16} | {bio_comment}")
        output.append("---------------------------------------------------------------------------------------------------")
    
    return "\n".join(output)