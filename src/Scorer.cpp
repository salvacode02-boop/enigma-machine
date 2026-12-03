#include "Scorer.hpp"

double IndexOfCoincidence::score(const std::string& text) const {
    long long counts[26] = {};
    long long n = 0;
    for (char ch : text) {
        if (ch >= 'A' && ch <= 'Z') {
            counts[ch - 'A']++;
            n++;
        }
    }
    if (n < 2) {
        return 0.0;
    }
    // IC = sum( n_i * (n_i - 1) ) / ( n * (n - 1) )
    double sum = 0.0;
    for (long long c : counts) {
        sum += static_cast<double>(c) * (c - 1);
    }
    return sum / (static_cast<double>(n) * (n - 1));
}
