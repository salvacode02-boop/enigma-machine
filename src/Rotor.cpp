#include "Rotor.hpp"
#include <stdexcept>

namespace {
// Convierte cualquier entero (incluso negativo) a 0..25.
int wrap(int n) {
    return ((n % 26) + 26) % 26;
}
}

Rotor::Rotor(const std::string& wiring, char notch, int ring, int position)
    : notch(notch - 'A'), ring(wrap(ring)), position(wrap(position)) {
    if (wiring.size() != 26) {
        throw std::invalid_argument("Rotor wiring must have 26 letters");
    }
    bool used[26] = {};
    for (int i = 0; i < 26; i++) {
        int out = wiring[i] - 'A';
        if (out < 0 || out >= 26 || used[out]) {
            throw std::invalid_argument("Rotor wiring must be a permutation of A-Z");
        }
        used[out] = true;
        forwardMap[i] = out;
        backwardMap[out] = i;
    }
    if (this->notch < 0 || this->notch >= 26) {
        throw std::invalid_argument("Rotor notch must be a letter A-Z");
    }
}

Rotor Rotor::fromName(const std::string& name, int ring, int position) {
    if (name == "I")   return Rotor("EKMFLGDQVZNTOWYHXUSPAIBRCJ", 'Q', ring, position);
    if (name == "II")  return Rotor("AJDKSIRUXBLHWTMCQGZNPYFVOE", 'E', ring, position);
    if (name == "III") return Rotor("BDFHJLCPRTXVZNYEIWGAKMUSQO", 'V', ring, position);
    if (name == "IV")  return Rotor("ESOVPZJAYQUIRHXLNFTGKDCMWB", 'J', ring, position);
    if (name == "V")   return Rotor("VZBRGITYUPSDNHLXAWMFJQOEKC", 'Z', ring, position);
    throw std::invalid_argument("Unknown rotor: " + name);
}

// 1) entrar: contacto fijo c -> contacto del rotor (c + position - ring)
// 2) cruzar el cable
// 3) salir: contacto del rotor -> contacto fijo (restar el mismo corrimiento)
int Rotor::forward(int c) const {
    int shift = position - ring;
    return wrap(forwardMap[wrap(c + shift)] - shift);
}

int Rotor::backward(int c) const {
    int shift = position - ring;
    return wrap(backwardMap[wrap(c + shift)] - shift);
}

Rotor& Rotor::operator++(){
    position = (position + 1) % 26;
    return *this;
}

bool Rotor::atNotch() const {
    return position == notch;
}

int Rotor::getPosition() const { return position; }
void Rotor::setPosition(int newPosition) { position = wrap(newPosition); }
int Rotor::getRing() const { return ring; }
void Rotor::setRing(int newRing) { ring = wrap(newRing); }
