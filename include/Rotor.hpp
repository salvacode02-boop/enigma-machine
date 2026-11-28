#ifndef ROTOR_HPP
#define ROTOR_HPP

#include <string>

class Rotor{
private:
    std::string wiring;
public:
    Rotor(const std::string& config);
    int forward(int pos) const;
    int backward(int pos) const;


};



#endif