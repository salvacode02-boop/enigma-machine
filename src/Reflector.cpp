#include "Reflector.hpp"
#include "errors.hpp"

Reflector::Reflector(const std::string& wiring) {
    if (wiring.size() != 26) {
        throw InvalidConfigError("Reflector wiring must have 26 letters");
    }
    for (int i = 0; i < 26; i++) {
        int out = wiring[i] - 'A';
        if (out < 0 || out >= 26) {
            throw InvalidConfigError("Reflector wiring must use letters A-Z");
        }
        map[i] = out;
    }
    for (int i = 0; i < 26; i++) {
        if (map[i] == i || map[map[i]] != i) {
            throw InvalidConfigError("Reflector must pair letters (no letter to itself)");
        }
    }
}

Reflector Reflector::fromName(const std::string& name) {
    if (name == "B") return Reflector("YRUHQSLDPXNGOKMIEBFZCWVJAT");
    if (name == "C") return Reflector("FVPJIAOYEDRZXWGCTKUQSBNMHL");
    throw InvalidConfigError("Unknown reflector: " + name);
}

int Reflector::forward(int c) const {
    return map[c];
}

int Reflector::backward(int c) const {
    return map[c];
}
