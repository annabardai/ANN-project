#include <iostream>
#include "mnist_read.h"
#include <string>

int main( ){
    mnist_read::MNISTData mnist;
    mnist = mnist_read::mnistread("input.dat");
    return 0;
}