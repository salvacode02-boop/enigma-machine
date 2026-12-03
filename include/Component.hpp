#ifndef COMPONENT_HPP
#define COMPONENT_HPP

class Component {
public:
    virtual ~Component() = default;

    virtual int forward(int c) const = 0;
    virtual int backward(int c) const = 0;
};

#endif
