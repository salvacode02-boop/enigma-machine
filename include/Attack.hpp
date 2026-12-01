#ifndef ATTACK_HPP
#define ATTACK_HPP

#include <string>
#include <vector>
#include "Scorer.hpp"

// Un orden de rotores: cuáles van a la izquierda, en medio y a la derecha.
struct RotorOrder {
    std::string left;
    std::string middle;
    std::string right;
};

// El mejor candidato encontrado por el ataque.
struct AttackResult {
    RotorOrder order;
    std::string positions;   // posiciones iniciales, p. ej. "QEV"
    double score;
    std::string plaintext;
};

// Ataque por fuerza bruta (solo texto cifrado):
// prueba los 60 órdenes de rotores (5·4·3) y las 17,576 posiciones (26³),
// descifra el mensaje con cada configuración y se queda con la que el Scorer
// considera más parecida al idioma.
//
// Supuestos (alcance del proyecto): anillos en AAA y tablero vacío.
class Attack {
private:
    std::string ciphertext;    // solo letras A-Z
    const Scorer& scorer;      // cualquier hija de Scorer (polimorfismo)
    std::string reflector;

public:
    // El Scorer se recibe por referencia: debe vivir más que el Attack.
    Attack(const std::string& ciphertext, const Scorer& scorer,
           const std::string& reflector = "B");

    // Los 60 órdenes posibles de 3 rotores distintos entre I..V.
    static std::vector<RotorOrder> allOrders();

    // Prueba las 17,576 posiciones de un solo orden.
    // Es const y no comparte estado: varios hilos pueden llamarla a la vez.
    AttackResult searchOrder(const RotorOrder& order) const;

    // Ataque secuencial sobre una lista de órdenes (por defecto, los 60).
    AttackResult run(const std::vector<RotorOrder>& orders) const;
    AttackResult run() const;

    const std::string& getCiphertext() const { return ciphertext; }
};

#endif
