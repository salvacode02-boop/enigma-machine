#ifndef COMPONENT_HPP
#define COMPONENT_HPP

// Base abstracta de todo lo que la señal atraviesa dentro de la máquina.
// Las letras se manejan como números: A=0 ... Z=25.
class Component {
public:
    virtual ~Component() = default;

    // Señal que va del teclado hacia el reflector.
    virtual int forward(int c) const = 0;
    // Señal que regresa del reflector hacia los focos.
    virtual int backward(int c) const = 0;
};

#endif
