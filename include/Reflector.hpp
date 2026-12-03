#ifndef REFLECTOR_HPP
#define REFLECTOR_HPP

#include <string>
#include "Component.hpp"

class Reflector : public Component {
private:
    int map[26];

public:
    explicit Reflector(const std::string& wiring);

    static Reflector fromName(const std::string& name);

    int forward(int c) const override;
    int backward(int c) const override;
};

#endif
