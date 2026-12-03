#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "AttackLog.hpp"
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

bool sameEntry(const LogEntry& a, const LogEntry& b) {
    return a.config == b.config && a.scorer == b.scorer && a.score == b.score &&
           a.seconds == b.seconds && a.threads == b.threads && a.letters == b.letters &&
           a.timestamp == b.timestamp;
}

int main() {
    const std::string path = "attack_log_test.bin";
    std::filesystem::remove(path);
    AttackLog log(path);

    check(log.size() == 0, "missing log has 0 entries");
    check(log.readAll().empty(), "missing log reads as empty");

    LogEntry first;
    first.config = Configuration("IV", "II", "V", "B", "AAA", "QEV");
    first.scorer = "IndexOfCoincidence -> 3-gram";
    first.score = -388.529;
    first.seconds = 2.31;
    first.threads = 8;
    first.letters = 112;
    first.timestamp = 1764720000;

    LogEntry second = first;
    second.config = Configuration("I", "II", "III", "C", "BUL", "XYZ", "AQ EZ");
    second.scorer = "IndexOfCoincidence";
    second.score = 0.0798;
    second.threads = 1;

    check(log.append(first) == 0, "append returns index 0 for the first entry");
    check(log.append(second) == 1, "append returns index 1 for the second entry");
    check(log.size() == 2, "log has 2 entries");
    check(std::filesystem::file_size(path) == AttackLog::HEADER_SIZE + 2 * AttackLog::RECORD_SIZE,
          "file size is header + 2 fixed-size records");

    check(sameEntry(log.read(1), second), "random access: read(1) returns the second entry");
    check(sameEntry(log.read(0), first), "random access: read(0) returns the first entry");
    std::vector<LogEntry> all = log.readAll();
    check(all.size() == 2 && sameEntry(all[0], first) && sameEntry(all[1], second),
          "readAll returns every entry in order");

    check(throws<InvalidConfigError>([&] { log.read(2); }), "read rejects an index past the end");
    check(throws<InvalidConfigError>([&] { log.read(-1); }), "read rejects a negative index");

    LogEntry longName = first;
    longName.scorer = std::string(50, 'X');
    log.append(longName);
    check(log.read(2).scorer == std::string(AttackLog::SCORER_SIZE - 1, 'X'),
          "a long scorer name is truncated to fit the record");

    std::ofstream("log_not_a_log.bin", std::ios::binary) << "hola mundo, no soy una bitacora";
    AttackLog wrong("log_not_a_log.bin");
    check(throws<CorruptFileError>([&] { wrong.size(); }), "size rejects a file that is not a log");
    check(throws<CorruptFileError>([&] { wrong.append(first); }),
          "append refuses to write into a file that is not a log");

    std::filesystem::copy_file(path, "log_cut.bin", std::filesystem::copy_options::overwrite_existing);
    std::ofstream("log_cut.bin", std::ios::binary | std::ios::app) << "X";
    AttackLog cut("log_cut.bin");
    check(throws<CorruptFileError>([&] { cut.size(); }), "size rejects an incomplete record");

    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
