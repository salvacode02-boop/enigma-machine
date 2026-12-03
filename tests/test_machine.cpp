#include <iostream>
#include <string>
#include "Machine.hpp"
#include "errors.hpp"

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
    Machine m = makeMachine(0);
    m.setPositions("AAA");
    check(m.encrypt("AAAAA") == "BDZGO", "AAAAA -> BDZGO (rings AAA)");

    Machine ringed = makeMachine(1);
    ringed.setPositions("AAA");
    check(ringed.encrypt("AAAAA") == "EWTYX", "AAAAA -> EWTYX (rings BBB)");

    m.setPositions("ADU");
    m.encrypt('A');
    check(m.getPositions() == "ADV", "ADU steps to ADV");
    m.encrypt('A');
    check(m.getPositions() == "AEW", "ADV steps to AEW (middle steps)");
    m.encrypt('A');
    check(m.getPositions() == "BFX", "AEW steps to BFX (double step)");

    Plugboard pb;
    pb.addPair('A', 'Q');
    pb.addPair('E', 'P');
    Machine withPlugs = makeMachine(0, pb);
    std::string text = "ESTEESUNMENSAJEDEPRUEBAMUYLARGOPARAQUEGIRENLOSROTORES";
    withPlugs.setPositions("QEV");
    std::string cipher = withPlugs.encrypt(text);
    withPlugs.setPositions("QEV");
    check(withPlugs.encrypt(cipher) == text, "decrypt(encrypt(text)) == text");

    bool noSelf = true;
    for (size_t i = 0; i < text.size(); i++) {
        if (cipher[i] == text[i]) noSelf = false;
    }
    check(noSelf, "no letter encrypts to itself");

    m.setPositions("AAA");
    check(m.encrypt("aa a-aa") == "BDZGO", "lowercase and non-letters are handled");

    bool threw = false;
    try { pb.addPair('A', 'B'); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "plugboard rejects a letter already in use");

    threw = false;
    try { Rotor::fromName("VI"); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "unknown rotor is rejected");

    threw = false;
    std::string message;
    try { m.setPositions("AB"); } catch (const EnigmaError& e) { threw = true; message = e.what(); }
    check(threw, "EnigmaError catches InvalidConfigError");
    check(message.find("Invalid configuration") == 0, "message has the error-type prefix");

    threw = false;
    try { Reflector::fromName("Z"); } catch (const std::exception&) { threw = true; }
    check(threw, "std::exception catches EnigmaError");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
