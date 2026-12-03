#ifndef ERRORS_HPP
#define ERRORS_HPP

#include <stdexcept>
#include <string>

class EnigmaError : public std::runtime_error {
public:
    explicit EnigmaError(const std::string& message)
        : std::runtime_error(message) {}
};

class InvalidConfigError : public EnigmaError {
public:
    explicit InvalidConfigError(const std::string& message)
        : EnigmaError("Invalid configuration: " + message) {}
};

class CorruptCorpusError : public EnigmaError {
public:
    explicit CorruptCorpusError(const std::string& message)
        : EnigmaError("Corrupt corpus: " + message) {}
};

class CorruptModelError : public EnigmaError {
public:
    explicit CorruptModelError(const std::string& message)
        : EnigmaError("Corrupt model: " + message) {}
};

class CorruptFileError : public EnigmaError {
public:
    explicit CorruptFileError(const std::string& message)
        : EnigmaError("Corrupt file: " + message) {}
};

#endif
