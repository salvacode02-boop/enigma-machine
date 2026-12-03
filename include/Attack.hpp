#ifndef ATTACK_HPP
#define ATTACK_HPP

#include <string>
#include <vector>
#include "Scorer.hpp"

struct RotorOrder {
    std::string left;
    std::string middle;
    std::string right;
};

struct AttackResult {
    RotorOrder order;
    std::string positions;
    double score;
    std::string plaintext;
};

class Attack {
private:
    std::string ciphertext;
    const Scorer& scorer;
    std::string reflector;

public:
    Attack(const std::string& ciphertext, const Scorer& scorer,
           const std::string& reflector = "B");

    static std::vector<RotorOrder> allOrders();

    AttackResult searchOrder(const RotorOrder& order) const;
    std::vector<AttackResult> searchOrderTop(const RotorOrder& order, size_t count) const;

    AttackResult run(const std::vector<RotorOrder>& orders) const;
    AttackResult run() const;

    std::vector<AttackResult> runTop(const std::vector<RotorOrder>& orders, size_t count) const;
    std::vector<AttackResult> runTwoPhase(const Scorer& finalScorer,
                                          const std::vector<RotorOrder>& orders,
                                          size_t candidates, size_t count) const;

    static std::vector<AttackResult> rescore(std::vector<AttackResult> results,
                                             const Scorer& scorer);

    const std::string& getReflector() const { return reflector; }

    const std::string& getCiphertext() const { return ciphertext; }
};

#endif
