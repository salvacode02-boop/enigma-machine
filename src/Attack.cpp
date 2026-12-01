#include "Attack.hpp"
#include "Machine.hpp"
#include "errors.hpp"
#include <cctype>
#include <limits>

Attack::Attack(const std::string& text, const Scorer& scorer, const std::string& reflector)
    : scorer(scorer), reflector(reflector) {
    for (char ch : text) {
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            ciphertext += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
    }
    if (ciphertext.empty()) {
        throw InvalidConfigError("Attack needs a ciphertext with letters");
    }
    Reflector::fromName(reflector);   // valida el nombre del reflector
}

std::vector<RotorOrder> Attack::allOrders() {
    const std::string names[5] = {"I", "II", "III", "IV", "V"};
    std::vector<RotorOrder> orders;
    for (int l = 0; l < 5; l++) {
        for (int m = 0; m < 5; m++) {
            for (int r = 0; r < 5; r++) {
                if (l != m && l != r && m != r) {
                    orders.push_back({names[l], names[m], names[r]});
                }
            }
        }
    }
    return orders;   // 5 · 4 · 3 = 60
}

AttackResult Attack::searchOrder(const RotorOrder& order) const {
    // La máquina se arma una vez por orden; para cada posición solo se
    // reinician las ventanas.
    Machine machine(Rotor::fromName(order.left), Rotor::fromName(order.middle),
                    Rotor::fromName(order.right), Reflector::fromName(reflector));

    AttackResult best{order, "AAA", -std::numeric_limits<double>::infinity(), ""};
    std::string positions = "AAA";

    for (int l = 0; l < 26; l++) {
        for (int m = 0; m < 26; m++) {
            for (int r = 0; r < 26; r++) {
                positions[0] = static_cast<char>('A' + l);
                positions[1] = static_cast<char>('A' + m);
                positions[2] = static_cast<char>('A' + r);
                machine.setPositions(positions);

                // Cifrar == descifrar: con la configuración correcta sale el original.
                std::string candidate = machine.encrypt(ciphertext);
                double value = scorer.score(candidate);
                if (value > best.score) {
                    best.score = value;
                    best.positions = positions;
                    best.plaintext = candidate;
                }
            }
        }
    }
    return best;
}

AttackResult Attack::run(const std::vector<RotorOrder>& orders) const {
    if (orders.empty()) {
        throw InvalidConfigError("Attack needs at least one rotor order");
    }
    AttackResult best = searchOrder(orders[0]);
    for (size_t i = 1; i < orders.size(); i++) {
        AttackResult candidate = searchOrder(orders[i]);
        if (candidate.score > best.score) {
            best = candidate;
        }
    }
    return best;
}

AttackResult Attack::run() const {
    return run(allOrders());
}
