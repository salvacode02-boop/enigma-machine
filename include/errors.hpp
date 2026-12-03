#ifndef ERRORS_HPP
#define ERRORS_HPP

#include <stdexcept>
#include <string>

// Jerarquía de excepciones del proyecto.
//
//   std::exception
//     └── std::runtime_error
//           └── EnigmaError              (base de todos los errores de Enigma)
//                 ├── InvalidConfigError  (rotores, reflector, tablero, posiciones, letras)
//                 ├── CorruptCorpusError  (texto de entrenamiento ilegible o vacío)
//                 └── CorruptModelError   (archivo binario de n-gramas dañado)
//
// Atrapar `const EnigmaError&` atrapa cualquiera de las hijas (polimorfismo).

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

#endif
