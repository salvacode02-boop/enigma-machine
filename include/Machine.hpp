#ifndef MACHINE_HPP
#define MACHINE_HPP

#include <string>
#include "Rotor.hpp"
#include "Reflector.hpp"
#include "Plugboard.hpp"

class Machine {
private:
    Rotor left;
    Rotor middle;
    Rotor right;
    Reflector reflector;
    Plugboard plugboard;

    void stepRotors();

public:
    Machine(const Rotor& left, const Rotor& middle, const Rotor& right,
            const Reflector& reflector, const Plugboard& plugboard = Plugboard());

    char encrypt(char letter);
    std::string encrypt(const std::string& text);

    void setPositions(const std::string& positions);
    std::string getPositions() const;
};

#endif
