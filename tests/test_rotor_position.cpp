// Rotor con posición y anillo.
#include <iostream>
#include "Rotor.hpp"

int failures = 0;

void check(bool ok, const char* name) {
    std::cout << (ok ? "  ok   " : "  FAIL ") << name << std::endl;
    if (!ok) failures++;
}

int main() {
    Rotor r = Rotor::fromName("I");

    check(r.forward(0) == 4, "position 0: A -> E");
    r.setPosition(1);
    check(r.forward(0) == 9, "position 1: A -> J");

    bool roundTrip = true;
    for (int p = 0; p < 26; p++) {
        r.setPosition(p);
        for (int i = 0; i < 26; i++) {
            if (r.backward(r.forward(i)) != i) roundTrip = false;
        }
    }
    check(roundTrip, "backward(forward(i)) == i for every position");

    r.setPosition(25);
    r.step();
    check(r.getPosition() == 0, "step from Z wraps to A");

    r.setPosition(16);  // Q es la muesca del rotor I
    check(r.atNotch(), "rotor I is at notch on Q");

    // Mismo corrimiento (position - ring) => misma sustitución.
    Rotor a = Rotor::fromName("I", 1, 1);
    Rotor b = Rotor::fromName("I", 0, 0);
    bool same = true;
    for (int i = 0; i < 26; i++) {
        if (a.forward(i) != b.forward(i)) same = false;
    }
    check(same, "ring and position shift cancel out");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
