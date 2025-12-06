Ιωάννης Χουστουλάκης 1115202300296 Άννα Μπαρδάι 11152000137 
Λογισμικό πολλαπλών αλγορίθμων για εύρεση προσεγγιστικά κοντινότερων γειτόνων (ANN)

Στην εργασία αυτή υλοποιείται ο αλγόριθμος nLSH μέσω των βιβλιοθηκών της Python Pytorch, Scikit-Learn και του Kahip,
με σκοπό την προσεγγιστική εύρεση των πλησιέστερων γειτόνων σε αυτά που δίνονται ως queries από τα sift και mnist datasets.

Οδηγίες χρήσης:

Εγκατάσταση απαραίτητων βιβλιοθηκών:
----
Στον φάκελο που βρίσκονται τα scripts:
Εγκατασταση Kahip, git, cmake:
sudo apt update
sudo apt install build-essential cmake git
sudo apt-get install build-essential cmake g++
git clone https://github.com/KaHIP/KaHIP.git
cd KaHIP
mkdir build
cd build
cmake ..
cd ..
cd ..
pip install torch
pip install scikit-learn
pip install numpy
pip install kahip

Εκτέλεση προγραμμάτων:
Κατασκευή ευρετηρίου με τις προεπιλεγμένες παραμέτρους για:

SIFT dataset (χρησιμοποιούνται τα αρχικά ονόματα των datasets):

python3 nlsh_build.py -d sift_learn.fvecs -i nlsh_index -type sift --knn 15 -m 100 --epochs 10
Αναζήτηση ερωτημάτων με τις προεπιλεγμένες παραμέτρους:
nlsh_search.py -d input.dat -q query.dat -i nlsh_index -o output.txt -type sift -N 10 -T 5
python3 nlsh_search.py -d sift_learn.fvecs -q sift_query.fvecs -i nlsh_index -o output.txt -type sift -N 10 -T 5

MNIST dataset:

python3 nlsh_build.py -d train-images.idx3-ubyte -i nlsh_index -type mnist --knn 15 -m 100 --epochs 10
python3 nlsh_search.py -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte -i nlsh_index -o output.txt -type mnist -N 10 -T 5

Παράμετροι για δοκιμές:

nlsh_build

    -d,  αρχειο Full dataset
    -i,  index file output
    -type, mnist ή sift
    --knn, αριθμός γειτόνωνν για κατασκευή του γράφου knn
    -m, αριθμός blocks για Kahip
    --imbalance, κλάσμα απόκλισης μεγέθους μεταξύ bins στο kahip
    --kahip_mode, 0=FAST,1=ECO,2=STRONG
    --layers, αριθμός στρωμάτων νευρωνικού δικτύου 
    --nodes, αριθμός κόμβων νευρωνικού δικτύου ανά στρώμα
    --epochs, περίοδοι εκτέλεσης του MLP
    --batch_size, μέγεθος δέσμης
    --lr, ρυθμός εκμάθησης
    --seed, φύτρο random seed (για αναπαραγωγή των ίδιων αποτελεσμάτων)
    --subset, για δοκιμές σε υποσύνολο του dataset αντί για το σύνολό του
  


nlsh_search
    -d, αρχειο Full dataset
    -q, query dataset
    -i, index file
    -o, output file
	-type, mnist ή sift
    -N, αριθμός πλησιέστερων γειτόντων
    -R, ακτίνα αναζήτησης
    -T, αριθμός bins προς έλεγχο
    -range, αν θα εκτελεστει range search
    --nodes, αριθμός κόμβων νευρωνικού δικτύου ανά στρώμα (απαραίτητο να είναι ίδιο με το nodes parameter του build)
    --layers, αριθμός στρωμάτων νευρωνικού δικτύου (απαραίτητο να είναι ίδιο με το layers parameter του build)
	
	
Αρχεία:
nlsh_build.py
Δοσμένου ενός dataset, παράγει ένα αρχείο ευρετηρίου με τους k γείτονες κάθε κόμβου

nlsh_search.py
Δοσμένου του ευρετηρίου του build και του query file, παράγει προσεγγιστικά τους γείτονες κάθε κόμβου
και αξιολογεί την απόδοση του αλγορίθμου συγκρίνοντάς τους με τις πραγματικές αποστάσεις.

mnist_read.py
Διαβάζει τα αρχεία της μορφής του MNIST dataset

sift_read.py
Διαβάζει τα αρχεία της μορφής του SIFT dataset

knn_graph.py 
Παράγει το γράφο των πλησιέστερων γειτόνων από το αρχικό dataset και το ευρετήριό τους,
λαμβάνοντάς τα σε μορφή vector του numpy.

kahip_transform.py
Χωρίζει το γράφο των γειτόνων σε παρόμοιου μεγέθους κομμάτια με τον αλγόριθμο KaHIP.

knn_graph_adjacency.py
Μετατρέπει το γράφο των knn σε πίνακα csr όπου κάθε στοιχείο έχει την τιμή 1 αν είναι
μόνο ο ένας κόμβος πλησιέστερος γείτονας του άλλου και 2 αν είναι αμοιβαίος.

train_kahip_classifier.py
Χρησιμοποιεί νευρωνικό δίκτυο για να δημιουργήσει ένα μοντέλο που προβλέπει τους
πλησιέστερους γείτονες ενός ερωτήματος βάσει του υπάρχοντος dataset.