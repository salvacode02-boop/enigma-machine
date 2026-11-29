// Máquina completa contra vectores de prueba conocidos de la Enigma I.
#include <iostream>
#include <string>
#include "Machine.hpp"

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "  ok   " : "  FAIL ") << name << std::endl;
    if (!ok) failures++;
}

Machine makeMachine(int ring, const Plugboard& plugboard = Plugboard()) {
    return Machine(Rotor::fromName("I", ring), Rotor::fromName("II", ring),
                   Rotor::fromName("III", ring), Reflector::fromName("B"), plugboard);
}

int main() {
    // I-II-III, B, anillos AAA, posiciones AAA: AAAAA -> BDZGO
    Machine m = makeMachine(0);
    m.setPositions("AAA");
    check(m.encrypt("AAAAA") == "BDZGO", "AAAAA -> BDZGO (rings AAA)");

    // Anillos BBB: AAAAA -> EWTYX
    Machine ringed = makeMachine(1);
    ringed.setPositions("AAA");
    check(ringed.encrypt("AAAAA") == "EWTYX", "AAAAA -> EWTYX (rings BBB)");

    // Double-stepping: ADU -> ADV -> AEW -> BFX
    m.setPositions("ADU");
    m.encrypt('A');
    check(m.getPositions() == "ADV", "ADU steps to ADV");
    m.encrypt('A');
    check(m.getPositions() == "AEW", "ADV steps to AEW (middle steps)");
    m.encrypt('A');
    check(m.getPositions() == "BFX", "AEW steps to BFX (double step)");

    // Cifrar == descifrar, con tablero.
    Plugboard pb;
    pb.addPair('A', 'Q');
    pb.addPair('E', 'P');
    Machine withPlugs = makeMachine(0, pb);
    std::string text = "ESTEESUNMENSAJEDEPRUEBAMUYLARGOPARAQUEGIRENLOSROTORES";
    withPlugs.setPositions("QEV");
    std::string cipher = withPlugs.encrypt(text);
    withPlugs.setPositions("QEV");
    check(withPlugs.encrypt(cipher) == text, "decrypt(encrypt(text)) == text");

    // Ninguna letra se cifra a sí misma.
    bool noSelf = true;
    for (size_t i = 0; i < text.size(); i++) {
        if (cipher[i] == text[i]) noSelf = false;
    }
    check(noSelf, "no letter encrypts to itself");

    // Minúsculas y espacios.
    m.setPositions("AAA");
    check(m.encrypt("aa a-aa") == "BDZGO", "lowercase and non-letters are handled");

    // Entradas inválidas lanzan excepción en lugar de tronar.
    bool threw = false;
    try { pb.addPair('A', 'B'); } catch (const std::invalid_argument&) { threw = true; }
    check(threw, "plugboard rejects a letter already in use");

    threw = false;
    try { Rotor::fromName("VI"); } catch (const std::invalid_argument&) { threw = true; }
    check(threw, "unknown rotor is rejected");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
