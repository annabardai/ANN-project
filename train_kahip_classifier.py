import numpy as np
import torch
import torch.nn as nn
import torch.optim as optim
from torch.utils.data import DataLoader, TensorDataset, random_split

class FeedforwardClassifier(nn.Module):
    def __init__(self, input_dim, num_classes, hidden_dim=64, num_layers=3):
        super().__init__()
        layers = [nn.Linear(input_dim, hidden_dim), nn.ReLU()] #using ReLU function according to assignment instructions
        # Add hidden layers
        for _ in range(num_layers - 1):
            layers += [nn.Linear(hidden_dim, hidden_dim), nn.ReLU()]
        layers += [nn.Linear(hidden_dim, num_classes)]  
        self.mlp = nn.Sequential(*layers) #build the model as a sequence of layers
    def forward(self, x): #forward pass through model
        return self.mlp(x)

def train_classifier(X, y, num_classes, batch_size=128, epochs=10, lr=1e-3, model=None, seed=1):
    # Set random seeds for reproducibility
    torch.manual_seed(seed)
    np.random.seed(seed)
    #convert inputs to tensors
    X_t = torch.tensor(X, dtype=torch.float32)
    y_t = torch.tensor(y, dtype=torch.long)
    dataset = TensorDataset(X_t, y_t) #create dataset object
    # 80/20 train/validation split
    val_size = int(0.2 * len(dataset))
    train_size = len(dataset) - val_size
    train_ds, val_ds = random_split(dataset, [train_size, val_size])
    train_loader = DataLoader(train_ds, batch_size=batch_size, shuffle=True)
    val_loader = DataLoader(val_ds, batch_size=batch_size)
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu") #use GPU if available
    # create model if not provided
    if model is None:
        model = FeedforwardClassifier(X.shape[1], num_classes)
    model = model.to(device)
    optimizer = optim.Adam(model.parameters(), lr=lr) #Adam optimizer
    criterion = nn.CrossEntropyLoss() #cross entropy includes softmax internally
    #training loop
    for epoch in range(epochs):
        model.train()
        train_loss = 0
        for xb, yb in train_loader:
            xb, yb = xb.to(device), yb.to(device)
            optimizer.zero_grad()
            logits = model(xb) #forward pass
            loss = criterion(logits, yb) #compute cross entropy loss
            loss.backward()
            optimizer.step() #update weights
            train_loss += loss.item() * xb.size(0) #total loss
        train_loss /= train_size
        # Validation
        model.eval() #set model to evaluation mode
        correct, total = 0, 0
        with torch.no_grad(): #no gradient computation
            for xb, yb in val_loader:
                xb, yb = xb.to(device), yb.to(device)
                logits = model(xb)
                preds = torch.argmax(logits, 1) #predicted class
                correct += (preds == yb).sum().item()
                total += yb.size(0)
        val_acc = correct / total
        print(f"Epoch {epoch+1}: Train loss {train_loss:.4f} | Val acc {val_acc:.4f}")
    return model

if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('--mnist', help='Path to MNIST image IDX file (for classifier training)', default=None)
    parser.add_argument('--sift', help='Path to SIFT vector file (for classifier training)', default=None)
    parser.add_argument('--labels', help='KaHIP partition label file', required=True)
    parser.add_argument('--epochs', type=int, default=20)
    parser.add_argument('--batch_size', type=int, default=128)
    parser.add_argument('--lr', type=float, default=1e-3)
    parser.add_argument('--nodes', type=int, default=64)
    parser.add_argument('--layers', type=int, default=3)
    parser.add_argument('--seed', type=int, default=1)
    args = parser.parse_args()

    # Load dataset
    if args.mnist:
        from mnist_read import mnistread
        mnist_data = mnistread(args.mnist, "mnist_vectors")
        X = np.load("mnist_vectors.npy")
    elif args.sift:
        from sift_read import siftread
        sift_data = siftread(args.sift, "sift_vectors")
        X = np.load("sift_vectors.npy")
    else:
        raise ValueError("you must specify either --mnist or --sift.")

    y = np.loadtxt(args.labels, dtype=int)
    assert len(X) == len(y), "feature and label counts do not match"

    num_classes = int(np.max(y)) + 1 #number of graph partitions-> number of classes
    # Initialize and train classifier model with specified parameters
    model = FeedforwardClassifier(
        input_dim=X.shape[1], 
        num_classes=num_classes, 
        hidden_dim=args.nodes, 
        num_layers=args.layers)
    model = train_classifier(X, y, num_classes, 
                            batch_size=args.batch_size, 
                            epochs=args.epochs, 
                            lr=args.lr, 
                            model=model, seed=args.seed)
    # Save model 
    torch.save(model.state_dict(), "kahip_classifier.pth")
    print("Model saved to kahip_classifier.pth")