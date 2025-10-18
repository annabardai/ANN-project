#include <iostream>
#include "mnist_read.h"
#include <string>
#include "lsh.h"
int main( ){
    MNISTData mnist;
    mnist = mnistread("input.dat");
    lsh lsh_instance(784, 4.0, 5, 10, 42);
    //lsh_instance.printparameters();
    lsh_instance.gp_hash(std::vector<unsigned char>(784,0),0,1000);
    return 0;
}