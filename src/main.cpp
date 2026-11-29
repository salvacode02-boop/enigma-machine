#include <iostream>
#include <string>
#include "Machine.hpp"

// Demo: rotores I-II-III, reflector B, anillos AAA, posiciones AAA,
// tablero con dos pares. Cifra un mensaje y luego lo descifra.
int main() {
    Plugboard plugboard;
    plugboard.addPair('A', 'Q');
    plugboard.addPair('E', 'P');

    Machine machine(Rotor::fromName("I"), Rotor::fromName("II"), Rotor::fromName("III"),
                    Reflector::fromName("B"), plugboard);

    std::string message = "ATAQUE AL AMANECER";

    machine.setPositions("AAA");
    std::string cipher = machine.encrypt(message);

    machine.setPositions("AAA");
    std::string plain = machine.encrypt(cipher);

    std::cout << "Mensaje:    " << message << std::endl;
    std::cout << "Cifrado:    " << cipher << std::endl;
    std::cout << "Descifrado: " << plain << std::endl;
    return 0;
}
