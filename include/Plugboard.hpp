#ifndef PLUGBOARD_HPP
#define PLUGBOARD_HPP

#include "Component.hpp"
#include <string>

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

    char operator[](char letter) const;

    int forward(int c) const override;
    int backward(int c) const override;
};

#endif
