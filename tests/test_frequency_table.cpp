#include <iostream>
#include <string>
#include "FrequencyTable.hpp"

static_assert(FrequencyTable<3>::SIZE == 17576, "26^3 must be 17576");
static_assert(FrequencyTable<4>::SIZE == 456976, "26^3 must be 456976");

int failures = 0;

void check(bool ok, const std::string& name){
    std::cout << (ok ? "ok " : "Fail    ") << name << std::endl;
    if(!ok) failures++;
}

int main(){

    check(FrequencyTable<3>::index("QUE") == 11340, "index QUE == 11340");
    check(FrequencyTable<3>::index("AAA") == 0, "index AAA == 0");
    check(FrequencyTable<3>::index("ZZZ") == 17575, "index ZZZ == 17575");

    FrequencyTable<3> table;
    table.add("QUE");
    table.add("QUE");
    table.add("ATA");

    check(table.getTotal() == 3, "There has to be 3 n-grams");

    check(table.count("QUE") == 2, "QUE counted twice");
    check(table.count("ATA") == 1, "ATA counted once");
    check(table.count("XYZ") == 0, "XYZ never added");

    bool threw = false;
    try{
        FrequencyTable<3>::index("QU");
    }catch(const InvalidConfigError& e){
        threw = true;
    }
    check(threw, "Index rejects wrong length");
    
    threw = false;
    try{
        table.add("Q1E");
    }catch(const InvalidConfigError&){
        threw = true;
    }
    check(threw, "Add rejects invalid letters");
    


    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
