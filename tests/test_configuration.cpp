#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "Configuration.hpp"
#include "errors.hpp"

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "  ok   " : "  FAIL ") << name << std::endl;
    if (!ok) failures++;
}

template <typename Error, typename Function>
bool throws(Function function) {
    try {
        function();
    } catch (const Error&) {
        return true;
    }
    return false;
}

std::string text(const Configuration& config) {
    std::ostringstream out;
    out << config;
    return out.str();
}

int main() {
    Plugboard board;
    board.addPair('A', 'Q');
    check(board['A'] == 'Q' && board['Q'] == 'A', "Plugboard[]: connected letters swap");
    check(board['q'] == 'A', "Plugboard[]: accepts lowercase");
    check(board['B'] == 'B', "Plugboard[]: unconnected letter maps to itself");
    check(throws<InvalidConfigError>([&] { board['1']; }), "Plugboard[]: rejects non-letters");

    Configuration standard;
    check(standard == Configuration("I", "II", "III", "B", "AAA", "AAA", ""),
          "default configuration is I-II-III B AAA AAA");

    Configuration messy("iv", "ii", "v", "b", "bul", "qev", "qa, ze");
    Configuration clean("IV", "II", "V", "B", "BUL", "QEV", "AQ EZ");
    check(messy == clean, "operator==: same key written differently");
    check(messy.getPlugboardPairs() == "AQ EZ", "plugboard pairs are normalized");
    check(clean != Configuration("IV", "II", "V", "B", "BUL", "QEW", "AQ EZ"),
          "operator!=: different positions");
    check(clean != Configuration("IV", "II", "V", "C", "BUL", "QEV", "AQ EZ"),
          "operator!=: different reflector");
    check(clean != Configuration("IV", "II", "V", "B", "BUL", "QEV", "AQ"),
          "operator!=: different plugboard");

    check(text(clean) == "IV-II-V | reflector B | rings BUL | positions QEV | plugboard AQ EZ",
          "operator<< prints the whole configuration");
    check(text(standard) == "I-II-III | reflector B | rings AAA | positions AAA | plugboard -",
          "operator<< prints - for an empty plugboard");

    Machine machine = standard.buildMachine();
    check(machine.encrypt("AAAAA") == "BDZGO", "buildMachine: AAAAA -> BDZGO");

    Plugboard manualBoard;
    manualBoard.addPair('A', 'Q');
    manualBoard.addPair('E', 'Z');
    Machine manual(Rotor::fromName("IV", 1, 16), Rotor::fromName("II", 20, 4),
                   Rotor::fromName("V", 11, 21), Reflector::fromName("B"), manualBoard);
    Machine built = clean.buildMachine();
    std::string message = "ELATAQUECOMENZARAALAMANECER";
    check(built.encrypt(message) == manual.encrypt(message),
          "buildMachine applies rings, positions and plugboard");

    check(throws<InvalidConfigError>([] { Configuration("I", "I", "III"); }), "rejects a repeated rotor");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "VI"); }), "rejects an unknown rotor");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "A"); }), "rejects an unknown reflector");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "B", "AA"); }), "rejects rings with 2 letters");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "B", "AAA", "A1A"); }), "rejects positions with digits");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "B", "AAA", "AAA", "ABC"); }), "rejects an incomplete pair");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "B", "AAA", "AAA", "AB AC"); }), "rejects a letter used twice");
    check(throws<InvalidConfigError>([] { Configuration("I", "II", "III", "B", "AAA", "AAA", "A1"); }), "rejects digits in the plugboard");
    check(throws<InvalidConfigError>([] {
              Configuration("I", "II", "III", "B", "AAA", "AAA", "AB CD EF GH IJ KL MN OP QR ST UV");
          }), "rejects more than 10 pairs");
    check(throws<EnigmaError>([] { Configuration("I", "I", "III"); }), "errors are EnigmaError (polymorphism)");

    clean.save("config_test.cfg");
    check(std::filesystem::file_size("config_test.cfg") == 4 + Configuration::RECORD_SIZE,
          "save: file is 4 + 31 bytes");
    check(Configuration::load("config_test.cfg") == clean, "save -> load gives the same configuration");

    Configuration full("V", "III", "I", "C", "ZZZ", "XYZ", "AB CD EF GH IJ KL MN OP QR ST");
    full.save("config_full.cfg");
    check(Configuration::load("config_full.cfg") == full, "save -> load with 10 pairs");

    std::ostringstream bytes;
    bytes << std::ifstream("config_test.cfg", std::ios::binary).rdbuf();
    const std::string good = bytes.str();

    struct BadFile { const char* name; std::string content; };
    std::string badRotor = good;
    badRotor[4] = 9;
    std::string badPairCount = good;
    badPairCount[4 + 10] = 11;
    BadFile badFiles[] = {
        {"cfg_bad_magic.cfg", "XXXX" + good.substr(4)},
        {"cfg_truncated.cfg", good.substr(0, 20)},
        {"cfg_extra.cfg", good + "X"},
        {"cfg_bad_rotor.cfg", badRotor},
        {"cfg_bad_pairs.cfg", badPairCount},
        {"cfg_not_config.cfg", "hola mundo"},
    };
    for (const BadFile& bad : badFiles) {
        std::ofstream(bad.name, std::ios::binary) << bad.content;
        check(throws<CorruptFileError>([&] { Configuration::load(bad.name); }),
              std::string("load rejects ") + bad.name);
    }
    check(throws<CorruptFileError>([] { Configuration::load("no_existe.cfg"); }),
          "load: missing file throws CorruptFileError");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
