#include "Rotor.hpp"


Rotor::Rotor(const std::string& config) : wiring(config){
}
int Rotor::forward(int pos) const{
    return wiring[pos] - 'A';
}
int Rotor::backward(int pos) const{
    return wiring.find('A' + pos);
}