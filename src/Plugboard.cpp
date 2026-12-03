#include "Plugboard.hpp"
#include "errors.hpp"
#include <cctype>

Plugboard::Plugboard() {
    clear();
}

void Plugboard::clear() {
    for (int i = 0; i < 26; i++) {
        map[i] = i;
    }
    pairCount = 0;
}

void Plugboard::addPair(char a, char b) {
    a = static_cast<char>(std::toupper(static_cast<unsigned char>(a)));
    b = static_cast<char>(std::toupper(static_cast<unsigned char>(b)));
    int x = a - 'A';
    int y = b - 'A';
    if (x < 0 || x >= 26 || y < 0 || y >= 26) {
        throw InvalidConfigError("Plugboard pairs must be letters A-Z");
    }
    if (x == y) {
        throw InvalidConfigError("Plugboard cannot connect a letter to itself");
    }
    if (map[x] != x || map[y] != y) {
        throw InvalidConfigError("Plugboard letter already in use");
    }
    if (pairCount >= MAX_PAIRS) {
        throw InvalidConfigError("Plugboard allows at most 10 pairs");
    }
    map[x] = y;
    map[y] = x;
    pairCount++;
}

int Plugboard::getPairCount() const {
    return pairCount;
}
std::string Plugboard::getMap() const {
    std::string result;
    for(auto i : map){
        result += char('A' + i);
    }
    return result;
}
char Plugboard::operator[](char letter) const {
    int x = std::toupper(static_cast<unsigned char>(letter)) - 'A';
    if (x < 0 || x >= 26) {
        throw InvalidConfigError("Plugboard index must be a letter A-Z");
    }
    return static_cast<char>('A' + map[x]);
}

int Plugboard::forward(int c) const {
    return map[c];
}

int Plugboard::backward(int c) const {
    return map[c];
}
