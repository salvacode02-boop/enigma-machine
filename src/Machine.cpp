#include "Machine.hpp"
#include <cctype>
#include <stdexcept>

Machine::Machine(const Rotor& left, const Rotor& middle, const Rotor& right,
                 const Reflector& reflector, const Plugboard& plugboard)
    : left(left), middle(middle), right(right),
      reflector(reflector), plugboard(plugboard) {
}

// Regla de double-stepping:
// - si el medio está en su muesca, avanzan medio y lento;
// - si no, pero el rápido está en su muesca, avanza el medio;
// - el rápido siempre avanza.
void Machine::stepRotors() {
    if (middle.atNotch()) {
        middle.step();
        left.step();
    } else if (right.atNotch()) {
        middle.step();
    }
    right.step();
}

char Machine::encrypt(char letter) {
    if (!std::isalpha(static_cast<unsigned char>(letter))) {
        throw std::invalid_argument("Machine can only encrypt letters A-Z");
    }
    int c = std::toupper(static_cast<unsigned char>(letter)) - 'A';

    stepRotors();

    c = plugboard.forward(c);
    c = right.forward(c);
    c = middle.forward(c);
    c = left.forward(c);
    c = reflector.forward(c);
    c = left.backward(c);
    c = middle.backward(c);
    c = right.backward(c);
    c = plugboard.backward(c);

    return static_cast<char>('A' + c);
}

std::string Machine::encrypt(const std::string& text) {
    std::string result;
    for (char ch : text) {
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            result += encrypt(ch);
        }
    }
    return result;
}

void Machine::setPositions(const std::string& positions) {
    if (positions.size() != 3) {
        throw std::invalid_argument("Positions must have 3 letters");
    }
    for (char ch : positions) {
        if (!std::isalpha(static_cast<unsigned char>(ch))) {
            throw std::invalid_argument("Positions must be letters A-Z");
        }
    }
    left.setPosition(std::toupper(static_cast<unsigned char>(positions[0])) - 'A');
    middle.setPosition(std::toupper(static_cast<unsigned char>(positions[1])) - 'A');
    right.setPosition(std::toupper(static_cast<unsigned char>(positions[2])) - 'A');
}

std::string Machine::getPositions() const {
    std::string result;
    result += static_cast<char>('A' + left.getPosition());
    result += static_cast<char>('A' + middle.getPosition());
    result += static_cast<char>('A' + right.getPosition());
    return result;
}
