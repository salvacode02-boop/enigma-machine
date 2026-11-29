// Prueba 2 del Rotor: todo el cableado.
// Para cada letra i (0..25), backward(forward(i)) debe regresar a i.
#include <iostream>
#include "Rotor.hpp"

int main(){
    Rotor r("EKMFLGDQVZNTOWYHXUSPAIBRCJ", 'Q');
    int failures = 0;

    for(int i = 0; i < 26; i++){
        if(r.backward(r.forward(i)) == i){
            std::cout << "Test passed for position: " << i << std::endl;
        } else {
            std::cout << "Test FAILED for position: " << i << std::endl;
            failures++;
        }
    }

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
