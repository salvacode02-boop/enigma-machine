#ifndef REFLECTOR_HPP
#define REFLECTOR_HPP

#include <string>
#include "Component.hpp"

// El reflector regresa la señal por los rotores. Es una involución:
// si A->Y entonces Y->A, y ninguna letra va a sí misma.
class Reflector : public Component {
private:
    int map[26];

public:
    explicit Reflector(const std::string& wiring);

    // Reflectores históricos "B" y "C".
    static Reflector fromName(const std::string& name);

    int forward(int c) const override;
    int backward(int c) const override;  // igual que forward
};

#endif
