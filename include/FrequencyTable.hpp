#ifndef FREQUENCYTABLE_HPP
#define FREQUENCYTABLE_HPP

#include <string>
#include "errors.hpp"

constexpr long long power26(int n) {
    long long result = 1;
    for(int i = 0; i < n; i++){
        result *= 26;
    }
    return result;
}

template<int N>
class FrequencyTable {
private:
    long long* counts;
    long long total;
public:
    FrequencyTable() : total(0){
        counts = new long long[SIZE];
        for(int i = 0; i < SIZE; i++){
            counts[i] = 0;
        }
    }
    FrequencyTable(const FrequencyTable& other) : total(other.total){
        counts = new long long[SIZE];
        for(int i = 0; i< SIZE; i++){
            counts[i] = other.counts[i];
        }
    }
    FrequencyTable& operator=(const FrequencyTable& other){
        if(this == &other){
            return *this;
        }
        for(int i = 0; i< SIZE; i++){
            counts[i] = other.counts[i];
        }
        total = other.total;
        return *this;
    }
    static constexpr long long SIZE = power26(N);
    
    static long long index(const std::string& ngram){
        if(ngram.size() != N){
            throw InvalidConfigError("N-gram size must be " + std::to_string(N));
        }
        long long result = 0;
        for(auto ch : ngram){
            if(ch < 'A' || ch > 'Z'){
                throw InvalidConfigError("N-gram must be a range between A-Z");
            }
            result = result * 26 + (ch - 'A');
        }
        return result;
    }
    void add(const std::string& ngram){
        long long idx = index(ngram);
        counts[idx] += 1;
        total += 1;
    }
    long long count(const std::string& ngram) const{
        return counts[index(ngram)];
    }
    long long getTotal() const{
        return total;
    }
    ~FrequencyTable(){
        delete[] counts;
    }
    
};

#endif