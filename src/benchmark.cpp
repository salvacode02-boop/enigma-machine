#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "Attack.hpp"
#include "Machine.hpp"
#include "errors.hpp"

struct BenchmarkRow {
    std::string label;
    unsigned threads;
    double medianSeconds;
    bool correct;
};

static double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    size_t middle = values.size() / 2;
    if (values.size() % 2 == 0) {
        return (values[middle - 1] + values[middle]) / 2.0;
    }
    return values[middle];
}

template <typename Function>
static double timeSeconds(Function function) {
    auto start = std::chrono::steady_clock::now();
    function();
    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(end - start).count();
}

static bool isExpected(const AttackResult& result, const std::string& plaintext) {
    return result.order.left == "IV" && result.order.middle == "II" &&
           result.order.right == "V" && result.positions == "QEV" &&
           result.plaintext == plaintext;
}

static int run(int argc, char* argv[]) {
    int repetitions = 3;
    if (argc > 1) {
        try {
            repetitions = std::stoi(argv[1]);
        } catch (const std::exception&) {
            repetitions = 0;
        }
        if (repetitions < 1) {
            throw InvalidConfigError("repetitions must be a positive integer");
        }
    }
    std::string csvPath = argc > 2 ? argv[2] : "benchmark.csv";

    std::cout << "Training trigram model from corpus_quijote_es.txt..." << std::endl;
    FrequencyTable<3> table;
    table.trainFromFile(std::string(ENIGMA_DATA_DIR) + "/corpus_quijote_es.txt");
    NGramScorer<3> scorer(table);

    std::string plaintext = FrequencyTable<3>::normalize(
        "El ataque comenzara al amanecer cuando las tropas crucen el rio. "
        "Todas las unidades deben mantener silencio de radio hasta nueva orden.");
    Machine machine(Rotor::fromName("IV"), Rotor::fromName("II"), Rotor::fromName("V"),
                    Reflector::fromName("B"));
    machine.setPositions("QEV");
    std::string ciphertext = machine.encrypt(plaintext);

    Attack attack(ciphertext, scorer);
    std::vector<RotorOrder> orders = Attack::allOrders();

    std::cout << "Message: " << plaintext.size() << " letters, key IV-II-V at QEV, reflector B\n"
              << "Search space: " << orders.size() << " rotor orders x 17576 positions = "
              << orders.size() * 17576 << " keys\n"
              << "Repetitions per configuration: " << repetitions << " (median reported)\n"
              << std::endl;

    std::vector<BenchmarkRow> rows;

    {
        std::vector<double> times;
        bool correct = true;
        for (int r = 0; r < repetitions; r++) {
            AttackResult result;
            times.push_back(timeSeconds([&]() { result = attack.run(orders); }));
            correct = correct && isExpected(result, plaintext);
        }
        rows.push_back({"sequential", 1, median(times), correct});
        std::cout << "  sequential done" << std::endl;
    }

    double baseline = rows[0].medianSeconds;

    std::cout << "\n"
              << std::left << std::setw(12) << "mode" << std::right << std::setw(9) << "threads"
              << std::setw(12) << "time (s)" << std::setw(10) << "speedup" << std::setw(12)
              << "efficiency" << std::setw(10) << "correct" << "\n"
              << std::string(65, '-') << "\n";
    for (const BenchmarkRow& row : rows) {
        double speedup = baseline / row.medianSeconds;
        std::cout << std::left << std::setw(12) << row.label << std::right << std::setw(9)
                  << row.threads << std::fixed << std::setprecision(3) << std::setw(12)
                  << row.medianSeconds << std::setprecision(2) << std::setw(10) << speedup
                  << std::setw(11) << speedup / row.threads * 100 << "%" << std::setw(10)
                  << (row.correct ? "yes" : "NO") << "\n";
    }

    std::ofstream csv(csvPath);
    if (!csv) {
        throw EnigmaError("cannot write " + csvPath);
    }
    csv << "mode,threads,median_seconds,speedup,efficiency,correct\n";
    for (const BenchmarkRow& row : rows) {
        double speedup = baseline / row.medianSeconds;
        csv << row.label << "," << row.threads << "," << std::fixed << std::setprecision(4)
            << row.medianSeconds << "," << speedup << "," << speedup / row.threads << ","
            << (row.correct ? "yes" : "no") << "\n";
    }
    std::cout << "\nResults saved to " << csvPath << std::endl;

    for (const BenchmarkRow& row : rows) {
        if (!row.correct) {
            return 1;
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const EnigmaError& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 2;
    }
}
