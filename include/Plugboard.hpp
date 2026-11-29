#ifndef PLUGBOARD_HPP
#define PLUGBOARD_HPP

#include "Component.hpp"
#include <string>

// Tablero de clavijas (Steckerbrett): intercambia pares de letras.
// Las letras sin cable pasan sin cambio.
class Plugboard : public Component {
private:
    int map[26];
    int pairCount;

public:
    static const int MAX_PAIRS = 10;

    Plugboard();

    void addPair(char a, char b);
    void clear();
    int getPairCount() const;
    std::string getMap() const;

    int forward(int c) const override;
    int backward(int c) const override;  // igual que forward (involución)
};

#endif
