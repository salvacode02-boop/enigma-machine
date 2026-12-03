#include "Configuration.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <istream>
#include <ostream>
#include "errors.hpp"

namespace {

const std::string ROTOR_NAMES[5] = {"I", "II", "III", "IV", "V"};
const char MAGIC[4] = {'E', 'N', 'G', 'C'};
const int PAIRS_OFFSET = 11;

std::string toUpper(const std::string& text) {
    std::string result;
    for (char ch : text) {
        result += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return result;
}

std::string threeLetters(const std::string& text, const std::string& what) {
    std::string result = toUpper(text);
    if (result.size() != 3) {
        throw InvalidConfigError(what + " must have 3 letters");
    }
    for (char ch : result) {
        if (ch < 'A' || ch > 'Z') {
            throw InvalidConfigError(what + " must be letters A-Z");
        }
    }
    return result;
}

int rotorIndex(const std::string& name) {
    for (int i = 0; i < 5; i++) {
        if (ROTOR_NAMES[i] == name) {
            return i;
        }
    }
    throw InvalidConfigError("Unknown rotor: " + name);
}

std::string pairLetters(const std::string& text) {
    std::string letters;
    for (char ch : text) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (std::isalpha(c)) {
            letters += static_cast<char>(std::toupper(c));
        } else if (std::isdigit(c)) {
            throw InvalidConfigError("Plugboard pairs must be letters A-Z");
        }
    }
    if (letters.size() % 2 != 0) {
        throw InvalidConfigError("Each plugboard pair needs two letters");
    }
    return letters;
}

}

Configuration::Configuration() : Configuration("I", "II", "III") {}

Configuration::Configuration(const std::string& leftName, const std::string& middleName,
                             const std::string& rightName, const std::string& reflectorName,
                             const std::string& ringLetters, const std::string& positionLetters,
                             const std::string& pairs)
    : left(toUpper(leftName)), middle(toUpper(middleName)), right(toUpper(rightName)),
      reflector(toUpper(reflectorName)),
      rings(threeLetters(ringLetters, "Rings")),
      positions(threeLetters(positionLetters, "Positions")) {
    rotorIndex(left);
    rotorIndex(middle);
    rotorIndex(right);
    if (left == middle || left == right || middle == right) {
        throw InvalidConfigError("A rotor cannot be used twice");
    }
    Reflector::fromName(reflector);

    std::string letters = pairLetters(pairs);
    Plugboard board;
    for (size_t i = 0; i < letters.size(); i += 2) {
        board.addPair(letters[i], letters[i + 1]);
    }
    for (char c = 'A'; c <= 'Z'; c++) {
        char partner = board[c];
        if (partner > c) {
            if (!plugboardPairs.empty()) {
                plugboardPairs += ' ';
            }
            plugboardPairs += c;
            plugboardPairs += partner;
        }
    }
}

Plugboard Configuration::buildPlugboard() const {
    Plugboard board;
    for (size_t i = 0; i < plugboardPairs.size(); i += 3) {
        board.addPair(plugboardPairs[i], plugboardPairs[i + 1]);
    }
    return board;
}

Machine Configuration::buildMachine() const {
    return Machine(Rotor::fromName(left, rings[0] - 'A', positions[0] - 'A'),
                   Rotor::fromName(middle, rings[1] - 'A', positions[1] - 'A'),
                   Rotor::fromName(right, rings[2] - 'A', positions[2] - 'A'),
                   Reflector::fromName(reflector), buildPlugboard());
}

std::string Configuration::getRotors() const {
    return left + "-" + middle + "-" + right;
}

const std::string& Configuration::getLeft() const { return left; }
const std::string& Configuration::getMiddle() const { return middle; }
const std::string& Configuration::getRight() const { return right; }
const std::string& Configuration::getReflector() const { return reflector; }
const std::string& Configuration::getRings() const { return rings; }
const std::string& Configuration::getPositions() const { return positions; }
const std::string& Configuration::getPlugboardPairs() const { return plugboardPairs; }

void Configuration::write(std::ostream& out) const {
    char record[RECORD_SIZE] = {};
    record[0] = static_cast<char>(rotorIndex(left) + 1);
    record[1] = static_cast<char>(rotorIndex(middle) + 1);
    record[2] = static_cast<char>(rotorIndex(right) + 1);
    record[3] = reflector[0];
    std::copy(rings.begin(), rings.end(), record + 4);
    std::copy(positions.begin(), positions.end(), record + 7);
    int count = 0;
    for (size_t i = 0; i < plugboardPairs.size(); i += 3) {
        record[PAIRS_OFFSET + 2 * count] = plugboardPairs[i];
        record[PAIRS_OFFSET + 2 * count + 1] = plugboardPairs[i + 1];
        count++;
    }
    record[10] = static_cast<char>(count);
    out.write(record, RECORD_SIZE);
}

Configuration Configuration::read(std::istream& in) {
    char record[RECORD_SIZE];
    if (!in.read(record, RECORD_SIZE)) {
        throw CorruptFileError("configuration record is truncated");
    }
    std::string names[3];
    for (int i = 0; i < 3; i++) {
        int index = static_cast<unsigned char>(record[i]);
        if (index < 1 || index > 5) {
            throw CorruptFileError("invalid rotor in configuration record");
        }
        names[i] = ROTOR_NAMES[index - 1];
    }
    int count = static_cast<unsigned char>(record[10]);
    if (count > Plugboard::MAX_PAIRS) {
        throw CorruptFileError("too many plugboard pairs in configuration record");
    }
    for (int i = PAIRS_OFFSET + 2 * count; i < RECORD_SIZE; i++) {
        if (record[i] != 0) {
            throw CorruptFileError("unexpected data in configuration record");
        }
    }
    try {
        return Configuration(names[0], names[1], names[2], std::string(1, record[3]),
                             std::string(record + 4, 3), std::string(record + 7, 3),
                             std::string(record + PAIRS_OFFSET, 2 * count));
    } catch (const InvalidConfigError& e) {
        throw CorruptFileError(std::string("invalid configuration record (") + e.what() + ")");
    }
}

void Configuration::save(const std::string& path) const {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        throw EnigmaError("Cannot write " + path);
    }
    file.write(MAGIC, 4);
    write(file);
    if (!file) {
        throw EnigmaError("Error while writing " + path);
    }
}

Configuration Configuration::load(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw CorruptFileError("cannot open " + path);
    }
    char magic[4];
    if (!file.read(magic, 4) || !std::equal(magic, magic + 4, MAGIC)) {
        throw CorruptFileError(path + " is not a configuration file");
    }
    Configuration config = read(file);
    if (file.peek() != EOF) {
        throw CorruptFileError(path + " has extra data");
    }
    return config;
}

bool Configuration::operator==(const Configuration& other) const {
    return left == other.left && middle == other.middle && right == other.right &&
           reflector == other.reflector && rings == other.rings &&
           positions == other.positions && plugboardPairs == other.plugboardPairs;
}

bool Configuration::operator!=(const Configuration& other) const {
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& out, const Configuration& config) {
    return out << config.getRotors() << " | reflector " << config.getReflector()
               << " | rings " << config.getRings() << " | positions " << config.getPositions()
               << " | plugboard "
               << (config.getPlugboardPairs().empty() ? "-" : config.getPlugboardPairs());
}
