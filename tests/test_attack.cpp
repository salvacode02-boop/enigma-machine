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
    IndexOfCoincidence ioc;
    check(ioc.score("AAAA") == 1.0, "IoC of identical letters is 1");
    check(ioc.score("ABCDEFGHIJKLMNOPQRSTUVWXYZ") == 0.0, "IoC of all-different letters is 0");
    check(ioc.score("A") == 0.0, "IoC of a single letter is 0");

    FrequencyTable<3> table;
    table.trainFromFile(std::string(ENIGMA_DATA_DIR) + "/corpus_es.txt");
    NGramScorer<3> trigrams(table);
    check(trigrams.score("ELATAQUECOMENZARAALAMANECER") > trigrams.score("XQZJWKVXQZJWKVXQZJWKVXQZJW"),
          "trigrams: Spanish scores higher than gibberish");
    check(trigrams.score("AB") == 0.0, "trigrams: text shorter than N scores 0");

    const Scorer* scorers[] = {&ioc, &trigrams};
    check(scorers[0]->name() == "IndexOfCoincidence" && scorers[1]->name() == "3-gram",
          "virtual name() dispatches to each subclass");

    std::vector<RotorOrder> orders = Attack::allOrders();
    std::set<std::string> distinct;
    for (const RotorOrder& o : orders) {
        distinct.insert(o.left + "-" + o.middle + "-" + o.right);
    }
    check(orders.size() == 60 && distinct.size() == 60, "60 distinct rotor orders (5*4*3)");

    std::string plain = FrequencyTable<3>::normalize(
        "El ataque comenzara al amanecer cuando las tropas crucen el rio. "
        "Todas las unidades deben mantener silencio de radio hasta nueva orden.");
    Machine machine(Rotor::fromName("IV"), Rotor::fromName("II"), Rotor::fromName("V"),
                    Reflector::fromName("B"));
    machine.setPositions("QEV");
    std::string cipher = machine.encrypt(plain);

    std::vector<RotorOrder> someOrders = {{"I", "II", "III"}, {"IV", "II", "V"}, {"V", "III", "I"}};

    for (const Scorer* scorer : scorers) {
        Attack attack(cipher, *scorer);
        AttackResult result = attack.run(someOrders);

        std::cout << "\n  [" << scorer->name() << "]\n"
                  << "    rotors:    " << result.order.left << "-" << result.order.middle
                  << "-" << result.order.right << "\n"
                  << "    positions: " << result.positions << "\n"
                  << "    score:     " << result.score << "\n"
                  << "    cipher:    " << attack.getCiphertext() << "\n"
                  << "    plaintext: " << result.plaintext << std::endl;

        bool found = result.order.left == "IV" && result.order.middle == "II" &&
                     result.order.right == "V" && result.positions == "QEV";
        check(found, scorer->name() + ": attack recovers IV-II-V at QEV");
        check(result.plaintext == plain, scorer->name() + ": attack recovers the plaintext");
    }

    bool threw = false;

    Attack topAttack(cipher, trigrams);
    AttackResult sequential = topAttack.run(someOrders);

    std::vector<AttackResult> top = topAttack.searchOrderTop({"IV", "II", "V"}, 5);
    bool sorted = top.size() == 5;
    for (size_t i = 1; i < top.size(); i++) {
        sorted = sorted && top[i - 1].score >= top[i].score;
    }
    check(sorted, "searchOrderTop returns 5 results sorted by score");
    AttackResult single = topAttack.searchOrder({"IV", "II", "V"});
    check(top[0].positions == single.positions && top[0].score == single.score,
          "searchOrderTop[0] is the same as searchOrder");

    std::vector<AttackResult> topSequential = topAttack.runTop(someOrders, 10);
    check(topSequential.size() == 10, "runTop returns the requested number of results");
    check(topSequential[0].positions == sequential.positions && topSequential[0].score == sequential.score,
          "runTop[0] is the same as run");
    bool topSorted = true;
    for (size_t i = 1; i < topSequential.size(); i++) {
        topSorted = topSorted && topSequential[i - 1].score >= topSequential[i].score;
    }
    check(topSorted, "runTop results are sorted by score");

    threw = false;
    try { topAttack.runTop({}, 5); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "runTop rejects an empty list of orders");

    threw = false;
    try { topAttack.runTop(someOrders, 0); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "runTop rejects keeping 0 results");

    Attack iocAttack(cipher, ioc);
    std::vector<AttackResult> twoPhase = iocAttack.runTwoPhase(trigrams, someOrders, 50, 3);
    check(twoPhase.size() == 3, "runTwoPhase returns the requested number of results");
    check(twoPhase[0].order.left == "IV" && twoPhase[0].order.middle == "II" &&
          twoPhase[0].order.right == "V" && twoPhase[0].positions == "QEV" &&
          twoPhase[0].plaintext == plain,
          "runTwoPhase (IoC -> trigrams) recovers IV-II-V at QEV");
    check(twoPhase[0].score == trigrams.score(twoPhase[0].plaintext),
          "runTwoPhase reports the score of the second scorer");
    check(twoPhase[0].score >= twoPhase[1].score && twoPhase[1].score >= twoPhase[2].score,
          "runTwoPhase results are sorted by the second scorer");

    threw = false;
    try { iocAttack.runTwoPhase(trigrams, someOrders, 2, 3); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "runTwoPhase rejects fewer candidates than results");

    std::vector<AttackResult> unsorted = {
        {{"I", "II", "III"}, "AAA", 0.0, "XQZJWKVXQZ"},
        {{"I", "II", "III"}, "AAB", 0.0, "ELATAQUECO"},
    };
    std::vector<AttackResult> rescored = Attack::rescore(unsorted, trigrams);
    check(rescored[0].positions == "AAB" && rescored[0].score > rescored[1].score,
          "rescore puts the Spanish candidate first");

    threw = false;
    try { Attack bad("123 !!!", ioc); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "attack rejects a ciphertext without letters");

    threw = false;
    try { Attack bad("ABC", ioc, "Z"); } catch (const InvalidConfigError&) { threw = true; }
    check(threw, "attack rejects an unknown reflector");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
