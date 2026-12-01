// Pruebas del Scorer (polimorfismo) y del ataque por fuerza bruta.
#include <iostream>
#include <string>
#include <set>
#include "Attack.hpp"
#include "Machine.hpp"
#include "errors.hpp"

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "  ok   " : "  FAIL ") << name << std::endl;
    if (!ok) failures++;
}

int main() {
    // --- Scorer: índice de coincidencia ---
    IndexOfCoincidence ioc;
    check(ioc.score("AAAA") == 1.0, "IoC of identical letters is 1");
    check(ioc.score("ABCDEFGHIJKLMNOPQRSTUVWXYZ") == 0.0, "IoC of all-different letters is 0");
    check(ioc.score("A") == 0.0, "IoC of a single letter is 0");

    // --- Scorer: n-gramas entrenados con el corpus ---
    FrequencyTable<3> table;
    table.trainFromFile(std::string(ENIGMA_DATA_DIR) + "/corpus_es.txt");
    NGramScorer<3> trigrams(table);
    check(trigrams.score("ELATAQUECOMENZARAALAMANECER") > trigrams.score("XQZJWKVXQZJWKVXQZJWKVXQZJW"),
          "trigrams: Spanish scores higher than gibberish");
    check(trigrams.score("AB") == 0.0, "trigrams: text shorter than N scores 0");

    // --- Polimorfismo: el mismo código usa cualquier Scorer ---
    const Scorer* scorers[] = {&ioc, &trigrams};
    check(scorers[0]->name() == "IndexOfCoincidence" && scorers[1]->name() == "3-gram",
          "virtual name() dispatches to each subclass");

    // --- Órdenes de rotores ---
    std::vector<RotorOrder> orders = Attack::allOrders();
    std::set<std::string> distinct;
    for (const RotorOrder& o : orders) {
        distinct.insert(o.left + "-" + o.middle + "-" + o.right);
    }
    check(orders.size() == 60 && distinct.size() == 60, "60 distinct rotor orders (5*4*3)");

    // --- Ataque: recuperar la llave de un mensaje real ---
    std::string plain = FrequencyTable<3>::normalize(
        "El ataque comenzara al amanecer cuando las tropas crucen el rio. "
        "Todas las unidades deben mantener silencio de radio hasta nueva orden.");
    Machine machine(Rotor::fromName("IV"), Rotor::fromName("II"), Rotor::fromName("V"),
                    Reflector::fromName("B"));
    machine.setPositions("QEV");
    std::string cipher = machine.encrypt(plain);

    // Para que la prueba sea rápida, se buscan solo 3 órdenes (el correcto y dos
    // falsos), con TODAS sus posiciones. El ataque completo (60 órdenes) se mide
    // en el benchmark.
    std::vector<RotorOrder> someOrders = {{"I", "II", "III"}, {"IV", "II", "V"}, {"V", "III", "I"}};

    for (const Scorer* scorer : scorers) {
        Attack attack(cipher, *scorer);
        AttackResult result = attack.run(someOrders);
        bool found = result.order.left == "IV" && result.order.middle == "II" &&
                     result.order.right == "V" && result.positions == "QEV";
        check(found, scorer->name() + ": attack recovers IV-II-V at QEV");
        check(result.plaintext == plain, scorer->name() + ": attack recovers the plaintext");
    }

    // --- Entradas inválidas ---
    bool threw = false;
    try { Attack bad("123 !!!", ioc); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "attack rejects a ciphertext without letters");

    threw = false;
    try { Attack bad("ABC", ioc, "Z"); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "attack rejects an unknown reflector");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
