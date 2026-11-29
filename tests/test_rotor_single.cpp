// Prueba 1 del Rotor: un solo cable (A -> E y de regreso).
// Rotor I: forward(0) debe dar 4, y backward(4) debe dar 0.
#include <iostream>
#include "Rotor.hpp"

int main(){
    Rotor r("EKMFLGDQVZNTOWYHXUSPAIBRCJ", 'Q');

    int value = r.forward(0);
    std::cout << "Forward: " << value << std::endl;
    std::cout << "Backward: " << r.backward(value) << std::endl;

    if(value != 4 || r.backward(value) != 0){
        std::cout << "FAILED" << std::endl;
        return 1;
    }
    std::cout << "PASSED" << std::endl;
    return 0;
}
