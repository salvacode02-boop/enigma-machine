#ifndef SCORER_HPP
#define SCORER_HPP

#include <string>
#include <vector>
#include <cmath>
#include "FrequencyTable.hpp"

class Scorer {
public:
    virtual ~Scorer() = default;
    virtual double score(const std::string& text) const = 0;
    virtual std::string name() const = 0;
};

class IndexOfCoincidence : public Scorer {
public:
    double score(const std::string& text) const override;
    std::string name() const override { return "IndexOfCoincidence"; }
};

template <int N>
class NGramScorer : public Scorer {
private:
    std::vector<double> logProb;

public:
    explicit NGramScorer(const FrequencyTable<N>& table)
        : logProb(FrequencyTable<N>::SIZE) {
        const double denominator = static_cast<double>(table.getTotal() + FrequencyTable<N>::SIZE);
        std::string ngram(N, 'A');
        for (long long i = 0; i < FrequencyTable<N>::SIZE; i++) {
            long long rest = i;
            for (int pos = N - 1; pos >= 0; pos--) {
                ngram[pos] = static_cast<char>('A' + rest % 26);
                rest /= 26;
            }
            logProb[i] = std::log10((table.count(ngram) + 1.0) / denominator);
        }
    }

    double score(const std::string& text) const override {
        double total = 0.0;
        long long index = 0;
        int lettersInWindow = 0;
        for (char ch : text) {
            if (ch < 'A' || ch > 'Z') {
                lettersInWindow = 0;
                index = 0;
                continue;
            }
            index = (index * 26 + (ch - 'A')) % FrequencyTable<N>::SIZE;
            if (++lettersInWindow >= N) {
                total += logProb[index];
            }
        }
        return total;
    }

    std::string name() const override { return std::to_string(N) + "-gram"; }
};

#endif
