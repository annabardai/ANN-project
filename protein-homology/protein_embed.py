import torch
import esm
import pickle
import argparse
from tqdm import tqdm
from utils import parse_fasta

def generate_embeddings(model, alphabet, sequences, device): #generates embeddings for a list of protein sequences.
    batch_converter = alphabet.get_batch_converter()
    embeddings = {}
    batch_size = 16 # processes sequences in batches to manage memory
    print(f"Generating embeddings for {len(sequences)} sequences...")

    with torch.no_grad(): #pytorch context manager to prevent gradient tracking, used for resource/memory management
        for i in tqdm(range(0, len(sequences), batch_size)): #tqdm: progress bar for the for loop
            batch_ids = list(sequences.keys())[i:i+batch_size]
            batch_seqs = [sequences[pid] for pid in batch_ids]

            # Truncate sequences to fit model context length
            truncated_seqs = []
            for seq_id, seq in zip(batch_ids, batch_seqs):
                if len(seq) > 1022:
                    seq = seq[:1022]
                truncated_seqs.append((seq_id, seq))

            if not truncated_seqs:
                continue

            batch_labels, batch_strs, batch_tokens = batch_converter(truncated_seqs)
            batch_tokens = batch_tokens.to(device)

            # Extract embeddings from the last layer (layer 6 for esm2_t6_8M_UR50D)
            results = model(batch_tokens, repr_layers=[6], return_contacts=False)
            token_representations = results["representations"][6]

            # Generate sequence-level embeddings via mean pooling
            for j, (protein_id, seq) in enumerate(truncated_seqs):
                # Exclude <cls> and <eos> tokens from the mean
                seq_reps = token_representations[j, 1 : len(seq) + 1]
                embedding = seq_reps.mean(0)
                embeddings[protein_id] = embedding.cpu().numpy()

    return embeddings

def main():
    parser = argparse.ArgumentParser(description="generates protein embeddings using ESM-2.")
    parser.add_argument("-i", "--input", required=True, help="input swissprot_50k.fasta")
    parser.add_argument("-o", "--output", required=True, help="output file to save embeddings")
    parser.add_argument("--subset", type=int, default=None, help="use a subset instead of the entire dataset") 
    args = parser.parse_args()

    # 1. Setup device (GPU if available)
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Using device: {device}")

    # 2. Load ESM-2 model
    print("Loading ESM-2 model (esm2_t6_8M_UR50D)...")
    model, alphabet = esm.pretrained.esm2_t6_8M_UR50D()
    model = model.to(device)
    model.eval()

    # 3. Read sequences from fasta file
    print(f"Reading sequences from {args.input}...")
    if args.subset:
        sequences = parse_fasta(args.input, limit=args.subset) # using a subset
    else:
        sequences = parse_fasta(args.input, limit=None) # using entire dataset

    # 4. Generate input dataset embeddings
    embeddings = generate_embeddings(model, alphabet, sequences, device)

    # 5. Save embeddings
    print(f"Saving {len(embeddings)} embeddings to {args.output}...")
    with open(args.output, 'wb') as f:
        pickle.dump(embeddings, f)

    print("Done.")

if __name__ == "__main__":
    main()