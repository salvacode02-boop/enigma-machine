#ifndef CONFIGURATION_HPP
#define CONFIGURATION_HPP

#include <iosfwd>
#include <string>
#include "Machine.hpp"

class Configuration {
private:
    std::string left;
    std::string middle;
    std::string right;
    std::string reflector;
    std::string rings;
    std::string positions;
    std::string plugboardPairs;

public:
    static const int RECORD_SIZE = 31;

    Configuration();
    Configuration(const std::string& leftName, const std::string& middleName,
                  const std::string& rightName, const std::string& reflectorName = "B",
                  const std::string& ringLetters = "AAA",
                  const std::string& positionLetters = "AAA",
                  const std::string& pairs = "");

    Machine buildMachine() const;
    Plugboard buildPlugboard() const;

    std::string getRotors() const;
    const std::string& getLeft() const;
    const std::string& getMiddle() const;
    const std::string& getRight() const;
    const std::string& getReflector() const;
    const std::string& getRings() const;
    const std::string& getPositions() const;
    const std::string& getPlugboardPairs() const;

    void write(std::ostream& out) const;
    static Configuration read(std::istream& in);

    void save(const std::string& path) const;
    static Configuration load(const std::string& path);

    bool operator==(const Configuration& other) const;
    bool operator!=(const Configuration& other) const;
};

std::ostream& operator<<(std::ostream& out, const Configuration& config);

#endif
