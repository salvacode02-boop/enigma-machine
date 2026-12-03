#include "AttackLog.hpp"
#include <algorithm>
#include <fstream>
#include "errors.hpp"

namespace {

const char MAGIC[4] = {'E', 'N', 'G', 'L'};

template <typename T>
void writeValue(std::ostream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
void readValue(std::istream& in, T& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(T));
}

LogEntry readEntry(std::istream& in) {
    LogEntry entry;
    entry.config = Configuration::read(in);
    char scorer[AttackLog::SCORER_SIZE];
    in.read(scorer, AttackLog::SCORER_SIZE);
    readValue(in, entry.score);
    readValue(in, entry.seconds);
    readValue(in, entry.threads);
    readValue(in, entry.letters);
    readValue(in, entry.timestamp);
    if (!in) {
        throw CorruptFileError("log record is truncated");
    }
    entry.scorer = std::string(scorer, std::find(scorer, scorer + AttackLog::SCORER_SIZE, '\0'));
    return entry;
}

}

AttackLog::AttackLog(const std::string& path) : path(path) {}

long long AttackLog::fileBytes() const {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return -1;
    }
    long long bytes = file.tellg();
    if (bytes == 0) {
        return 0;
    }
    char magic[HEADER_SIZE];
    file.seekg(0);
    if (!file.read(magic, HEADER_SIZE) || !std::equal(magic, magic + HEADER_SIZE, MAGIC)) {
        throw CorruptFileError(path + " is not an attack log");
    }
    if ((bytes - HEADER_SIZE) % RECORD_SIZE != 0) {
        throw CorruptFileError(path + " has an incomplete record");
    }
    return bytes;
}

long long AttackLog::size() const {
    long long bytes = fileBytes();
    if (bytes <= 0) {
        return 0;
    }
    return (bytes - HEADER_SIZE) / RECORD_SIZE;
}

long long AttackLog::append(const LogEntry& entry) const {
    long long bytes = fileBytes();
    std::ofstream file(path, std::ios::binary | std::ios::app);
    if (!file) {
        throw EnigmaError("Cannot write " + path);
    }
    if (bytes <= 0) {
        file.write(MAGIC, HEADER_SIZE);
    }
    entry.config.write(file);
    char scorer[SCORER_SIZE] = {};
    std::copy_n(entry.scorer.begin(), std::min<size_t>(entry.scorer.size(), SCORER_SIZE - 1), scorer);
    file.write(scorer, SCORER_SIZE);
    writeValue(file, entry.score);
    writeValue(file, entry.seconds);
    writeValue(file, entry.threads);
    writeValue(file, entry.letters);
    writeValue(file, entry.timestamp);
    if (!file) {
        throw EnigmaError("Error while writing " + path);
    }
    return bytes <= 0 ? 0 : (bytes - HEADER_SIZE) / RECORD_SIZE;
}

LogEntry AttackLog::read(long long index) const {
    long long count = size();
    if (index < 0 || index >= count) {
        throw InvalidConfigError("log entry " + std::to_string(index) + " does not exist (the log has " +
                                 std::to_string(count) + " entries)");
    }
    std::ifstream file(path, std::ios::binary);
    file.seekg(HEADER_SIZE + index * RECORD_SIZE);
    return readEntry(file);
}

std::vector<LogEntry> AttackLog::readAll() const {
    long long count = size();
    std::vector<LogEntry> entries;
    if (count == 0) {
        return entries;
    }
    std::ifstream file(path, std::ios::binary);
    file.seekg(HEADER_SIZE);
    for (long long i = 0; i < count; i++) {
        entries.push_back(readEntry(file));
    }
    return entries;
}

const std::string& AttackLog::getPath() const {
    return path;
}
