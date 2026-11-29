#ifndef MACHINE_HPP
#define MACHINE_HPP

#include <string>
#include "Rotor.hpp"
#include "Reflector.hpp"
#include "Plugboard.hpp"

// Enigma I / M3: 3 rotores + reflector + tablero.
// Cifrar y descifrar es la misma operación (con la misma configuración inicial).
class Machine {
private:
    Rotor left;      // rotor lento
    Rotor middle;    // rotor medio
    Rotor right;     // rotor rápido
    Reflector reflector;
    Plugboard plugboard;

    void stepRotors();

public:
    Machine(const Rotor& left, const Rotor& middle, const Rotor& right,
            const Reflector& reflector, const Plugboard& plugboard = Plugboard());

    // Cifra una letra (A-Z o a-z). Avanza los rotores antes de cifrar.
    char encrypt(char letter);
    // Cifra un texto. Convierte a mayúsculas e ignora lo que no sea letra.
    std::string encrypt(const std::string& text);

    // Posiciones de ventana como texto de 3 letras, de izquierda a derecha: "ADU".
    void setPositions(const std::string& positions);
    std::string getPositions() const;
};

#endif
