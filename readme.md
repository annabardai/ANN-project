Ιωάννης Χουστουλάκης 1115202300296
Άννα Μπαρδάι 11152000137
Λογισμικό πολλαπλών αλγορίθμων για εύρεση προσεγγιστικά κοντινότερων γειτόνων (ANN)

Το πρόγραμμα αυτό υλοποιεί διάφορους αλγόριθμους με τους οποίους επιχειρούμε την εύρεση κοντινότερων σημείων σε αυτά που δίνονται ως queries από τα sift και mnist datasets, και αξιολογούν συγκριτικά την απόδοσή τους μεταξύ διαφορετικών αλγορίθμων καθώς και των ίδιων αλγορίθμων με διαφορετικές παραμέτρους.
Συγκεκριμένα υλοποιούνται οι αλγόριθμοι LSH, Hypercube, IVFFlat και IVFPQ.

Οδηγίες εκτέλεσης:
Η εκτέλεση των αλγορίθμων με τα αντίστοιχα datasets υλοποιείται μέσω του makefile που περιλαμβάνεται. Μέσα στο makefile μπορούν να τροποποιηθούν οι παράμετροι που δίνονται για κάθε αλγόριθμο.
Για εκτέλεση LSH:
make test_mnist_lsh
(προεπιλεγμένες πάραμετροι: k=2, L=10, w=1024)
make test_sift_lsh 
(προεπιλεγμένες πάραμετροι: k=2, L=10, w=4)
αντίστοιχα για το mnist και για το sift.

Για Hypercube:
make test_mnist_hypercube
(kproj=14 w=1000, M=1000, probes=400)
make test_sift_hypercube
(kproj=14 w=4 M=10, probes =2)

IVFFlat:
make test_mnist_ivfflat
(kclusters = 50 nprobe=5 R=2000)
make test_sift_ivfflat
(kclusters = 50 nprobe=5 R=2)

IVFPQ
make test_mnist_ivfpq
(kclusters = 50 nprobe=5 M=16 nbits=8 R=2000)
make test_sift_ivfpq
(kclusters = 50 nprobe=5 M=16 nbits=8 R=2)

common_utils.h
Υλοποιεί βοηθητικές συναρτήσεις που υπολογίζουν μετρικές που θέλουμε, το recall, approximation factor, average query time, 
χρησιμοποιούνται στο grid_search_hypercube.cpp, grid_search_lsh.cpp

distance.cpp
Συνάρτηση που υπολογίζει την ευκλείδεια απόσταση μεταξύ 2 σημείων δοσμένων διαστάσεων.

distance.h
Headers του distance.cpp

grid_search_hypercube.cpp
Script που δοκιμάζει διάφορους συνδυασμούς παραμέτρων του hypercube.

grid_search_lsh.cpp
Όμοια με το προηγούμενο για το hypercube.

hypercube_template.tpp
Υλοποιεί τον αλγόριθμο hypecube με πολυμορφισμό για διαφορετικούς τύπους εισόδων.

hypercube.h
Header file με δηλώσεις για την κλάση Hypercube

ivfflat_template.tpp
Υλοποιεί τον αλγόριθμο IVFFlat.

ivfflat.h
Header file με δηλώσεις για την κλάση IVFFlat.

ivfpq_template.tpp
Υλοποιεί τον αλγόριθμο IVFPQ.

ivfpq.h
Header file με δηλώσεις για την κλάση IVFPQ.

kmeans.h
Υλοποιεί τον αλγόριθμο K-means που κάνει τη συσταδοποίηση χρησιμοποιώντας τον αλγόριθμο Lloyd.

lsh_template.tpp
Υλοποιεί τον αλγόριθμο LSH.

lsh_utils.tpp
Συναρτήσεις που χρησιμοποιεί το LSH και το Hypercube.

lsh_utils.h
Header file του lsh_utils.tpp

main.cpp
Συνδυάζει όλα τα αρχεία, κάνει parse τα arguments, εκτελεί τον κατάλληλο αλγόριθμο και τυπώνει τα αποτελέσματα.

mnist_read.cpp
Διαβάζει το dataset από το αρχείο του mnist

mnist_read.h
Header file του mnist_read.cpp

search.cpp
Υλοποιεί τις συναρτήσεις που βρίσκουν τους κοντινότερους γείτονες και τους γείτονες σε δοσμένη εμβέλεια(range).

search.h
Header file του search.cpp

SIFT_read.cpp
Διαβάζει το dataset από το αρχείο του SIFT.

SIFT_read.h
Header file του SIFT_read.cpp

utils.cpp
Υλοποιεί τη συναρτήση που κάνει την εκτύπωση με το σωστό formatting, το argument parsing και τον υπολογισμό των μετρικών

utils.h
Header file του utils.cpp