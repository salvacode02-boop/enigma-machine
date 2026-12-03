#include <iostream>
#include <string>
#include <limits>
#include "Machine.hpp"
#include "errors.hpp"

static int run() {
    char a, b;
    Plugboard plugboard;
    while(plugboard.getPairCount() < Plugboard::MAX_PAIRS){
        std::cout << "Ingrese el par de letras: ";
        std::cin >> a >> b;
        if(!std::cin){
            std::cout << "\nEntrada terminada" << std::endl;
            return 1;
        }
        if(a == '0' || b == '0') break;
        try{
            plugboard.addPair(a, b);
        } catch(const InvalidConfigError& e){
            std::cout << "Error: " << e.what() << std::endl;
        }
        

    }
    std::cout << "Plugboard map: " << plugboard.getMap() << std::endl;

    Machine machine(Rotor::fromName("I"), Rotor::fromName("II"), Rotor::fromName("III"),
                    Reflector::fromName("B"), plugboard);

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string message = "";
    std::cout <<"Ingrese el mensaje a cifrar: ";
    std::getline(std::cin, message);
    if(!std::cin){
        std::cout << "\nEntrada terminada" << std::endl;
        return 1;
    }
    

    machine.setPositions("AAA");
    std::string cipher = machine.encrypt(message);

    machine.setPositions("AAA");
    std::string plain = machine.encrypt(cipher);

    std::cout << "Mensaje:    " << message << std::endl;
    std::cout << "Cifrado:    " << cipher << std::endl;
    std::cout << "Descifrado: " << plain << std::endl;
    return 0;
}


// Red de seguridad: ningún error sale de main sin un mensaje claro.
int main() {
    try {
        return run();
    } catch (const EnigmaError& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 2;
    }
}
