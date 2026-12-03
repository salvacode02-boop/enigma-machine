#include "Attack.hpp"
#include "Machine.hpp"
#include "errors.hpp"
#include <algorithm>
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
    Reflector::fromName(reflector);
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
    return orders;
}

AttackResult Attack::searchOrder(const RotorOrder& order) const {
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

std::vector<AttackResult> Attack::searchOrderTop(const RotorOrder& order, size_t count) const {
    if (count == 0) {
        throw InvalidConfigError("Attack needs to keep at least one result");
    }
    Machine machine(Rotor::fromName(order.left), Rotor::fromName(order.middle),
                    Rotor::fromName(order.right), Reflector::fromName(reflector));

    std::vector<AttackResult> top;
    std::string positions = "AAA";

    for (int l = 0; l < 26; l++) {
        for (int m = 0; m < 26; m++) {
            for (int r = 0; r < 26; r++) {
                positions[0] = static_cast<char>('A' + l);
                positions[1] = static_cast<char>('A' + m);
                positions[2] = static_cast<char>('A' + r);
                machine.setPositions(positions);

                std::string candidate = machine.encrypt(ciphertext);
                double value = scorer.score(candidate);
                if (top.size() < count || value > top.back().score) {
                    auto place = std::find_if(top.begin(), top.end(),
                                              [value](const AttackResult& result) {
                                                  return result.score < value;
                                              });
                    top.insert(place, AttackResult{order, positions, value, candidate});
                    if (top.size() > count) {
                        top.pop_back();
                    }
                }
            }
        }
    }
    return top;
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

std::vector<AttackResult> Attack::runTop(const std::vector<RotorOrder>& orders, size_t count) const {
    if (orders.empty()) {
        throw InvalidConfigError("Attack needs at least one rotor order");
    }
    if (count == 0) {
        throw InvalidConfigError("Attack needs to keep at least one result");
    }

    std::vector<AttackResult> best;
    for (const RotorOrder& order : orders) {
        std::vector<AttackResult> local = searchOrderTop(order, count);
        best.insert(best.end(), local.begin(), local.end());
        std::stable_sort(best.begin(), best.end(),
                         [](const AttackResult& a, const AttackResult& b) { return a.score > b.score; });
        if (best.size() > count) {
            best.erase(best.begin() + static_cast<std::ptrdiff_t>(count), best.end());
        }
    }
    return best;
}

std::vector<AttackResult> Attack::runTwoPhase(const Scorer& finalScorer,
                                              const std::vector<RotorOrder>& orders,
                                              size_t candidates, size_t count) const {
    if (count == 0 || candidates < count) {
        throw InvalidConfigError("Two-phase attack needs at least as many candidates as results");
    }
    std::vector<AttackResult> results = rescore(runTop(orders, candidates), finalScorer);
    if (results.size() > count) {
        results.erase(results.begin() + static_cast<std::ptrdiff_t>(count), results.end());
    }
    return results;
}

std::vector<AttackResult> Attack::rescore(std::vector<AttackResult> results, const Scorer& scorer) {
    for (AttackResult& result : results) {
        result.score = scorer.score(result.plaintext);
    }
    std::stable_sort(results.begin(), results.end(),
                     [](const AttackResult& a, const AttackResult& b) { return a.score > b.score; });
    return results;
}
