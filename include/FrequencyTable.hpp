#ifndef FREQUENCYTABLE_HPP
#define FREQUENCYTABLE_HPP

#include <string>
#include <cctype>
#include <fstream>
#include <sstream>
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
    void train(const std::string& text){
        std::string clean = normalize(text);
        for(size_t i = 0;i + N <= clean.size();i++){
            add(clean.substr(i, N));
        }
    }
    void trainFromFile(const std::string& path){
        std::string text;
        long long before = total;
        std::ifstream file(path);
        if(!file){
            throw CorruptCorpusError("Cannot open file " + path);
        }
        std::ostringstream buffer;
        buffer << file.rdbuf();
        text = buffer.str();
        train(text);
        if(before == total){
            throw CorruptCorpusError("Not usable text in " + path);
        }
    }
    static std::string normalize(const std::string& text){
        std::string result = "";
        unsigned char letter, second;
        for(size_t   ch = 0; ch < text.size(); ch++){
            letter = text[ch];
            if(std::isalpha(letter)){
               result += static_cast<char>(std::toupper(letter));
            }else if(letter == 0xC3 && ch + 1 < text.size()){
                second = text[ch + 1] & ~0x20;
                letter = accentToLetter(second);
                if(letter != 0){
                    result += letter;
                }
                ch++;
                
            }
        }
        return result;
    }
    static unsigned char accentToLetter(unsigned char c){
        switch (c)
        {
        case 0x81:
            return 'A';
        case 0x89:
            return 'E';
        case 0x8D:
            return 'I';
        case 0x93:
            return 'O';
        case 0x9C:
        case 0x9A:
            return 'U';
        case 0x91:
            return 'N';
        default:
            break;
        }
        return 0;
    }
    ~FrequencyTable(){
        delete[] counts;
    }
    
};

#endif