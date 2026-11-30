#ifndef ROTOR_HPP
#define ROTOR_HPP

#include <string>
#include "Component.hpp"

class Rotor : public Component {
private:
    int forwardMap[26];   // contacto de entrada (del rotor) -> contacto de salida
    int backwardMap[26];  // el mismo cableado recorrido al revés (precalculado)
    int notch;            // posición en la que el rotor empuja al siguiente
    int ring;             // Ringstellung: corre el cableado respecto a las letras
    int position;         // letra visible en la ventana

public:
    Rotor(const std::string& wiring, char notch, int ring = 0, int position = 0);

    // Rotores históricos I..V (Enigma I / M3).
    static Rotor fromName(const std::string& name, int ring = 0, int position = 0);

    Rotor& operator++();

    int forward(int c) const override;
    int backward(int c) const override;

    bool atNotch() const;

    int getPosition() const;
    void setPosition(int newPosition);
    int getRing() const;
    void setRing(int newRing);
};

#endif
