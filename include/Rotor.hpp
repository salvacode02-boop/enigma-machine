#ifndef ROTOR_HPP
#define ROTOR_HPP

#include <string>
#include "Component.hpp"

class Rotor : public Component {
private:
    int forwardMap[26];
    int backwardMap[26];
    int notch;
    int ring;
    int position;

public:
    Rotor(const std::string& wiring, char notch, int ring = 0, int position = 0);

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
