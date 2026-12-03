#ifndef ATTACK_LOG_HPP
#define ATTACK_LOG_HPP

#include <cstdint>
#include <string>
#include <vector>
#include "Configuration.hpp"

struct LogEntry {
    Configuration config;
    std::string scorer;
    double score = 0.0;
    double seconds = 0.0;
    std::uint32_t threads = 0;
    std::uint32_t letters = 0;
    std::int64_t timestamp = 0;
};

class AttackLog {
private:
    std::string path;

    long long fileBytes() const;

public:
    static const int HEADER_SIZE = 4;
    static const int SCORER_SIZE = 32;
    static const int RECORD_SIZE = Configuration::RECORD_SIZE + SCORER_SIZE + 8 + 8 + 4 + 4 + 8;

    explicit AttackLog(const std::string& path);

    long long append(const LogEntry& entry) const;
    long long size() const;
    LogEntry read(long long index) const;
    std::vector<LogEntry> readAll() const;

    const std::string& getPath() const;
};

#endif
